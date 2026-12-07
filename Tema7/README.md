# Tema 7 (Lucrare 8) – Fire de execuție, semafoare, RAII, smart pointers

Aplicație demonstrativă în C++17, construită cu CMake: o bibliotecă statică
(`planificator`) și un executabil (`tema7`).

Partea principală este o versiune cu **fire de execuție** a planificatorului
lui Feri pentru AVR
([avr-simple-scheduler](https://github.com/ferenc-nemeth/avr-simple-scheduler)):

- task-urile se execută periodic și au stările Blocat / Gata / Suspendat;
- fiecare task comută un LED;
- task-ul roșu pornește Suspendat.

## Structura

```
Tema7/
├── CMakeLists.txt         # biblioteca statică + executabilul + Threads
├── README.md
├── include/
│   ├── semafor.h          # Semafor + GardaSemafor (RAII)
│   ├── jurnal.h           # log thread-safe (mutex + lock_guard)
│   ├── led.h              # LED simulat
│   └── planificator.h     # Task, Stare, Planificator
└── src/
    ├── semafor.cpp  jurnal.cpp  led.cpp  planificator.cpp
    └── main.cpp           # 4 demonstrații
```

## Build, rulare, clean

```bash
cmake -S . -B build
cmake --build build
./build/tema7
```

Demonstrația cu eroare de compilare (copierea unui `unique_ptr`):

```bash
cmake -S . -B build_err -DDEMO_COPIERE_UNIQUE_PTR=ON && cmake --build build_err
```

Clean: `rm -rf build build_err`

> Timpii din jurnal și ordinea unor mesaje diferă puțin de la o rulare la
> alta. Asta e normal la firele de execuție.

---

## 1. Fire de execuție și semafoare (2p)

**`std::thread`** (demo 1a): pornește 3 fire, iar `join()` face ca `main` să
aștepte terminarea lor. Dacă un `std::thread` e distrus fără `join()`,
programul se oprește cu `std::terminate`.

**Semaforul** (`semafor.h`) este un contor protejat.

| Operație | Ce face |
|---|---|
| `acquire()` (P / wait) | dacă contorul e 0, firul **doarme**; altfel contor-- |
| `release()` (V / signal) | contor++ și trezește un fir care așteaptă |

Clasa e construită din `std::mutex` + `std::condition_variable`. În C++20
există direct `std::counting_semaphore`, cu aceeași interfață.

Semafoarele sunt folosite în trei feluri:

1. **Ordine între fire** (1b, ping-pong): două semafoare, `randPing(1)` și
   `randPong(0)`. Fiecare fir face `acquire` pe al lui și `release` pe al
   celuilalt, așa că mesajele alternează mereu.
2. **Limitarea accesului** (2c, parcarea): `Semafor locuri(2)` lasă cel mult
   2 mașini în același timp.
3. **Semnalizare producător → consumator** (4, planificatorul):
   - firul **timer** (în AVR, întreruperea de timer) face `release()` pentru
     fiecare task devenit Gata;
   - firul **execuție** (în AVR, bucla din `main`) face `acquire()` și doarme
     cât timp nu are ce executa.

| avr-simple-scheduler | aici |
|---|---|
| `OS_TaskCreate()` | `Planificator::adaugaTask()` |
| `OS_TaskTimer()` în ISR | `buclaTimer()` pe firul timer |
| `OS_TaskExecution()` în `while(1)` | `buclaExecutie()` pe firul execuție |
| BLOCKED / READY / SUSPENDED | `Stare::Blocat / Gata / Suspendat` |

## 2. Mutex-uri / semafoare RAII (2p)

RAII înseamnă că **constructorul ia resursa, iar destructorul o eliberează**.
Destructorul rulează garantat la ieșirea din scope, inclusiv la `return` și la
excepții.

| Clasă RAII | Constructor | Destructor | Unde |
|---|---|---|---|
| `std::lock_guard<std::mutex>` | `lock()` | `unlock()` | `Jurnal::scrie`, `Planificator`, demo 2a/2b |
| `std::unique_lock<std::mutex>` | `lock()` | `unlock()` | `Semafor::acquire`, pentru că `cv.wait()` trebuie să poată debloca temporar mutex-ul |
| `GardaSemafor` (scrisă de noi) | `acquire()` | `release()` | parcarea (2c) |

Demonstrații:

- **2a, data race**: 4 fire × 200000 de incrementări.
  - Fără mutex se pierd incrementări, pentru că `++x` înseamnă citire,
    modificare și scriere, iar firele se suprapun.
  - Cu `lock_guard` rezultatul e exact 800000.
- **2b, excepție**:
  - Cu `lock()` / `unlock()` manual, excepția sare peste `unlock()`, iar
    mutex-ul rămâne blocat (deadlock).
  - Cu `lock_guard`, mutex-ul e eliberat.
- **2c**: `GardaSemafor` eliberează locul automat când lambda se termină.
  Maximul de mașini parcate simultan este 2.

`GardaSemafor`, `Semafor` și `Planificator` au copierea `= delete`. Dacă s-ar
copia o gardă, s-ar face `release()` de două ori (Item 14).

## 3. Pointeri RAII – smart pointers (2p)

| Pointer | Semnificație | Unde |
|---|---|---|
| `std::unique_ptr` | **un singur** proprietar; nu se copiază, doar se mută | 3a; task-urile: `make_unique<Task>` → `std::move` în `adaugaTask` → `vector<unique_ptr<Task>>` în planificator |
| `std::shared_ptr` | proprietate **comună**; contorul de referințe se vede cu `use_count()`; obiectul se șterge când dispare ultimul | 3b; `Jurnal` partajat între fire; LED-ul verde e partajat între `main` și lambda task-ului |
| `std::weak_ptr` | **observă** fără să dețină; `lock()` dă un `shared_ptr` dacă obiectul mai există | 3c; task-ul roșu: după `rosu.reset()` în `main`, task-ul afișează „nu mai exista” |

- `make_unique` / `make_shared` sunt preferate față de `new`.
- `get()` dă un pointer simplu care **nu deține** obiectul (`coadaGata_`).
- La final, destructorii afișați arată că totul s-a eliberat singur, fără
  niciun `delete` scris de mână.

## Build (4p)

Un singur `CMakeLists.txt`, în rădăcina temei:

- `set(CMAKE_CXX_STANDARD 17)`.
- `find_package(Threads REQUIRED)` caută biblioteca de fire a sistemului
  (pthread).
- `add_library(planificator STATIC src/...)` face biblioteca din toate
  sursele, în afară de `main.cpp`, cu
  `target_include_directories(... PUBLIC include)`.
- `target_link_libraries(planificator PUBLIC Threads::Threads)`. Fiind
  `PUBLIC`, și executabilul primește automat `-pthread`.
- `add_executable(tema7 src/main.cpp)` leagă doar biblioteca și primește de
  la ea include-urile și firele.
- Avertismentele sunt `PRIVATE`, puse pe ambele target-uri; opțiunea
  `DEMO_COPIERE_UNIQUE_PTR` e transmisă prin `target_compile_definitions`.

## Commit-uri organizate

```bash
git add CMakeLists.txt .gitignore
git commit -m "Tema 7: structura proiectului si CMakeLists (+ Threads)"
git add include/semafor.h src/semafor.cpp
git commit -m "Semafor (mutex + condition_variable) si GardaSemafor RAII"
git add include/jurnal.h src/jurnal.cpp include/led.h src/led.cpp
git commit -m "Jurnal thread-safe cu lock_guard si Led"
git add include/planificator.h src/planificator.cpp
git commit -m "Planificator dupa avr-simple-scheduler: fir timer + fir executie"
git add src/main.cpp
git commit -m "Aplicatia demonstrativa: fire, semafoare, RAII, smart pointers"
git add README.md
git commit -m "README"
```
