# Tema 6 (Lucrare 7) – Operatori, moștenire, namespaces

Aplicație demonstrativă în C++17, construită cu CMake. Proiectul are o
bibliotecă statică (`geometrie`) și un executabil (`tema6`) care o
folosește. Tema aplicației sunt formele geometrice.

## Structura

```
Tema6/
├── CMakeLists.txt         # biblioteca statică + executabilul
├── README.md
├── include/
│   ├── punct.h            # Punct + operatori, namespace geometrie::util
│   ├── desenabil.h        # INTERFAȚA IDesenabil
│   ├── forma.h            # clasa ABSTRACTĂ Forma
│   ├── cerc.h             # subclasa 1
│   ├── dreptunghi.h       # subclasa 2
│   └── poligon.h          # subclasa 3 (heap: copy/move)
└── src/
    ├── punct.cpp  forma.cpp  cerc.cpp  dreptunghi.cpp  poligon.cpp
    └── main.cpp           # demoOperatori / demoMostenire / demoNamespaces
```

## Build, rulare, clean

```bash
cmake -S . -B build
cmake --build build
./build/tema6
```

Demonstrația cu eroare de compilare (instanțierea clasei abstracte `Forma`):

```bash
cmake -S . -B build_err -DDEMO_CLASA_ABSTRACTA=ON && cmake --build build_err
```

Clean: `rm -rf build build_err`

---

## 1. Supraîncărcarea operatorilor (2p)

Fișiere: `punct.h/.cpp`, `poligon.h/.cpp`, `forma.h/.cpp`

| Operator | Unde | Ce arată |
|---|---|---|
| `+`, `-`, `==`, `!=` | `Punct` (ne-membri) | operatori aritmetici și de comparație |
| `<<` | `Punct`, `Forma` | trebuie să fie **ne-membru**, pentru că în stânga e `std::ostream` |
| `+=` | `Poligon` (membru) | returnează `*this`, deci se poate înlănțui |
| `[]` | `Poligon` | două versiuni, normală și `const`; returnează referință |
| `<` | `Forma` | compară ariile; se folosește la `std::sort` |
| **`=` copy** | `Poligon::operator=(const Poligon&)` | copie adâncă |
| **`=` move** | `Poligon::operator=(Poligon&&) noexcept` | preia tabloul |

Pentru operatorii de atribuire, ideea de bază este că **obiectul din stânga
există deja**, spre deosebire de constructori:

- **copy =**
  1. verifică auto-atribuirea (`p = p`);
  2. **întâi** alocă tabloul nou, **apoi** îl șterge pe cel vechi, ca să nu se piardă datele dacă `new` aruncă;
  3. copiază și partea de bază (`Forma::operator=(alt)`);
  4. `return *this`.
- **move =**
  1. eliberează tabloul propriu;
  2. îl preia pe cel al sursei;
  3. lasă sursa goală (`nullptr`, 0);
  4. `return *this`.

`main` arată diferența dintre:

- `Poligon copie = tri;`, care apelează **copy constructorul** (obiect nou);
- `patrat = tri;`, care apelează **copy assignment** (obiect existent);
- `Poligon mutat = std::move(copie);`, care apelează **move constructorul**;
- `patrat = std::move(mutat);` și `patrat = Poligon(...)` (temporar), care apelează **move assignment**.

`Poligon` are toate cele 5 funcții speciale (destructor, copy ctor, copy =,
move ctor, move =), pentru că gestionează memorie pe heap (*rule of five*).

## 2. Moștenire, funcții virtuale, pur virtuale, interfețe (2p)

```
IDesenabil (interfață)         deseneaza() = 0
     ▲
   Forma (clasă abstractă)      arie() = 0, perimetru() = 0, tip() virtuală
     ▲          ▲          ▲
   Cerc    Dreptunghi    Poligon
```

- **Interfața** `IDesenabil` are numai funcții pur virtuale și un destructor
  virtual, fără date membre. C++ nu are cuvântul `interface`.
- **Clasa abstractă** `Forma` are funcții pur virtuale (`= 0`), dar și date
  (`nume_`) și funcții implementate. Nu se poate instanția (vezi opțiunea
  `DEMO_CLASA_ABSTRACTA`).
- **Funcție virtuală care nu e pură**: `tip()` are implementare în `Forma`.
  `Cerc` și `Dreptunghi` o suprascriu, iar `Poligon` nu o suprascrie, așa că
  afișează „forma”.
- **Dynamic binding**: `vector<unique_ptr<Forma>>` conține obiecte de tipuri
  diferite. `descriere()` este ne-virtuală, dar apelează `arie()` și `tip()`,
  care sunt virtuale, deci rulează funcția clasei reale.
- **`override`**: compilatorul verifică dacă funcția chiar suprascrie una
  virtuală.
- **Destructor virtual**: `forme.clear()` afișează `~Cerc` și apoi `~Forma`.
  Fără `virtual`, s-ar apela doar `~Forma`.
- Constructorii și operatorii de copiere din `Forma` sunt `protected`, ca să
  nu se poată copia „o formă oarecare” printr-o referință `Forma&` (*slicing*).

## 3. Namespaces (2p)

| Concept | Unde |
|---|---|
| namespace propriu | `geometrie` (toată biblioteca) |
| namespace imbricat, sintaxă C++17 | `geometrie::util::distanta` (`punct.cpp`) |
| namespace **anonim** (vizibil doar în fișierul `.cpp`) | `PI` în `cerc.cpp`, `copiazaVarfuri` în `poligon.cpp` |
| alias | `namespace geo = geometrie;` (`main.cpp`) |
| using-declaration (un singur nume) | `using geometrie::Punct;` |
| using-directive (toate numele) | `using namespace geometrie::util;`, într-un bloc `{}` |
| același nume în namespace-uri diferite | `text::afiseaza` și `json::afiseaza` |

## CMake (3p)

Un singur `CMakeLists.txt`, în rădăcina temei:

- `set(CMAKE_CXX_STANDARD 17)` pentru tot proiectul.
- `add_library(geometrie STATIC src/...)` face o bibliotecă statică din toate
  sursele, în afară de `main.cpp`.
- `target_include_directories(geometrie PUBLIC include)` face ca oricine
  leagă biblioteca să primească automat calea `include/`.
- `add_executable(tema6 src/main.cpp)` și
  `target_link_libraries(tema6 PRIVATE geometrie)`.
- Avertismentele (`-Wall -Wextra -Wpedantic`) sunt `PRIVATE`, puse pe ambele
  target-uri cu un `foreach`.
- `option(DEMO_CLASA_ABSTRACTA ...)` e transmisă codului prin
  `target_compile_definitions`.

## Commit-uri organizate (1p)

```bash
git add CMakeLists.txt .gitignore
git commit -m "Tema 6: structura proiectului si CMakeLists"
git add include/punct.h src/punct.cpp
git commit -m "Punct: operatori + - == != << si namespace geometrie::util"
git add include/desenabil.h include/forma.h src/forma.cpp
git commit -m "Interfata IDesenabil si clasa abstracta Forma"
git add include/cerc.h src/cerc.cpp include/dreptunghi.h src/dreptunghi.cpp
git commit -m "Subclasele Cerc si Dreptunghi"
git add include/poligon.h src/poligon.cpp
git commit -m "Poligon: copy/move constructor si copy/move assignment, += [] =="
git add src/main.cpp
git commit -m "Aplicatia demonstrativa: operatori, mostenire, namespaces"
git add README.md
git commit -m "README"
```

Adaugă `build*/` în `.gitignore`.
