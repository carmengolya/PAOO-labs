#include "cerc.h"
#include "dreptunghi.h"
#include "poligon.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

// =============================================================================
//  NAMESPACES în aplicație
// =============================================================================

// Alias: "geo" e un nume mai scurt pentru "geometrie"
namespace geo = geometrie;

// Două namespace-uri proprii cu o funcție cu ACELAȘI nume: afiseaza().
// Nu e conflict, pentru că numele complete diferă: text::afiseaza / json::afiseaza.
namespace text {
void afiseaza(const geo::Punct& p) { std::cout << "punct " << p << '\n'; }
}

namespace json {
void afiseaza(const geo::Punct& p)
{
    std::cout << "{ \"x\": " << p.x << ", \"y\": " << p.y << " }\n";
}
}

namespace grafica {
// Primește INTERFAȚA: funcționează cu orice clasă care implementează IDesenabil
void deseneaza(const geo::IDesenabil& obiect)
{
    std::cout << "  [grafica] ";
    obiect.deseneaza(std::cout);   // apel virtual
    std::cout << '\n';
}
}

static void titlu(const char* t)
{
    std::cout << "\n==================== " << t << " ====================\n";
}

// =============================================================================
//  1) SUPRAÎNCĂRCAREA OPERATORILOR
// =============================================================================
static void demoOperatori()
{
    titlu("1. Supraincarcarea operatorilor");

    std::cout << "-- Punct: + - == != << --\n";
    geo::Punct a{1, 2};
    geo::Punct b{3, 4};
    std::cout << "  a = " << a << ", b = " << b << '\n';
    std::cout << "  a + b = " << a + b << ", b - a = " << b - a << '\n';
    std::cout << std::boolalpha << "  a == b: " << (a == b)
              << ", a != b: " << (a != b) << '\n';

    std::cout << "\n-- Poligon: += [] == --\n";
    geo::Poligon tri("contur", {{0, 0}, {4, 0}, {0, 3}});
    std::cout << "  tri[1] = " << tri[1] << '\n';
    tri[1] = {6, 0};                                  // operator[] returnează referință
    std::cout << "  dupa tri[1] = {6,0}: tri[1] = " << tri[1] << '\n';
    (tri += geo::Punct{1, 4}) += geo::Punct{0, 4};   // += returnează *this => se înlănțuie
    std::cout << "  dupa doua += are " << tri.numarVarfuri() << " varfuri\n";

    std::cout << "\n-- Copy constructor (obiect NOU dintr-unul existent) --\n";
    geo::Poligon copie = tri;                         // NU e operator=, e copy ctor!
    copie.redenumeste("copie");
    std::cout << "  copie == tri: " << (copie == tri) << '\n';
    copie[0] = {9, 9};                                // copie adâncă: tri nu se schimbă
    std::cout << "  dupa copie[0] = {9,9}: tri[0] = " << tri[0]
              << ", copie == tri: " << (copie == tri) << '\n';

    std::cout << "\n-- Copy assignment operator (obiectul exista deja) --\n";
    geo::Poligon patrat("patrat", {{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    patrat = tri;                                     // operator=(const Poligon&)
    std::cout << "  patrat are acum " << patrat.numarVarfuri() << " varfuri\n";
    patrat.redenumeste("patrat");
    patrat = patrat;                                  // auto-atribuire

    std::cout << "\n-- Move constructor --\n";
    geo::Poligon mutat = std::move(copie);            // copie e "golit"
    mutat.redenumeste("mutat");
    std::cout << "  mutat are " << mutat.numarVarfuri() << " varfuri, copie are "
              << copie.numarVarfuri() << '\n';

    std::cout << "\n-- Move assignment operator --\n";
    patrat = std::move(mutat);                        // operator=(Poligon&&)
    patrat.redenumeste("patrat");
    std::cout << "  patrat are " << patrat.numarVarfuri() << " varfuri, mutat are "
              << mutat.numarVarfuri() << '\n';
    std::cout << "  dintr-un obiect temporar (rvalue) se alege automat move =:\n";
    patrat = geo::Poligon("temporar", {{0, 0}, {1, 0}, {0, 1}});
    patrat.redenumeste("patrat");

    std::cout << "\n-- Iesire din functie: se distrug obiectele locale --\n";
}

// =============================================================================
//  2) MOȘTENIRE, FUNCȚII VIRTUALE / PUR VIRTUALE, INTERFEȚE
// =============================================================================
static void demoMostenire()
{
    titlu("2. Mostenire, functii virtuale, interfete");

#ifdef DEMO_CLASA_ABSTRACTA
    geo::Forma f("abstracta");   // EROARE: Forma are funcții pur virtuale
#endif

    // Pointeri la clasa de BAZĂ către obiecte DERIVATE
    std::vector<std::unique_ptr<geo::Forma>> forme;
    forme.push_back(std::make_unique<geo::Cerc>("roata", geo::Punct{0, 0}, 1));
    forme.push_back(std::make_unique<geo::Dreptunghi>("usa", geo::Punct{0, 0}, 1, 2));
    forme.push_back(std::make_unique<geo::Poligon>(
        "acoperis", std::initializer_list<geo::Punct>{{0, 0}, {4, 0}, {2, 2}}));

    std::cout << "\n-- Apel prin Forma& -> se executa functia clasei reale --\n";
    for (const auto& f : forme)
        std::cout << "  " << *f << '\n';             // operator<< -> descriere() -> virtuale
    std::cout << "  (Poligon nu suprascrie tip() => se foloseste Forma::tip())\n";

    std::cout << "\n-- Prin interfata IDesenabil --\n";
    for (const auto& f : forme)
        grafica::deseneaza(*f);                      // Forma& -> IDesenabil&

    std::cout << "\n-- Sortare dupa arie cu operator< --\n";
    std::sort(forme.begin(), forme.end(),
              [](const auto& x, const auto& y) { return *x < *y; });
    for (const auto& f : forme)
        std::cout << "  " << f->nume() << " (" << f->arie() << ")\n";

    std::cout << "\n-- Distrugere prin pointer la baza (destructor virtual) --\n";
    forme.clear();   // întâi ~Derivata, apoi ~Forma, pentru fiecare
}

// =============================================================================
//  3) NAMESPACES
// =============================================================================
static void demoNamespaces()
{
    titlu("3. Namespaces");

    // a) Nume complet (calificat)
    geometrie::Punct p{3, 4};
    std::cout << "  geometrie::util::distanta(O, p) = "
              << geometrie::util::distanta({0, 0}, p) << '\n';

    // b) Alias de namespace
    std::cout << "  geo::util::distanta(O, p)       = " << geo::util::distanta({}, p) << '\n';

    // c) using-declaration: aduce UN SINGUR nume în scope-ul curent
    using geometrie::Punct;
    Punct q{1, 1};

    // d) using-directive: aduce TOATE numele din geometrie::util
    {
        using namespace geometrie::util;
        std::cout << "  distanta(p, q) = " << distanta(p, q) << '\n';
    }

    // e) Aceeași funcție, două namespace-uri diferite
    std::cout << "  text::afiseaza(q) -> ";
    text::afiseaza(q);
    std::cout << "  json::afiseaza(q) -> ";
    json::afiseaza(q);

    // f) PI din cerc.cpp este într-un namespace ANONIM => nu e accesibil aici
    // std::cout << PI;   // eroare: 'PI' was not declared in this scope
}

int main()
{
    std::cout << std::unitbuf;

    demoOperatori();
    demoMostenire();
    demoNamespaces();

    std::cout << "\nGata.\n";
    return 0;
}
