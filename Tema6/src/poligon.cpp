#include "poligon.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

// Funcție ajutătoare vizibilă doar în acest fișier (namespace anonim)
namespace {
geometrie::Punct* copiazaVarfuri(const geometrie::Punct* sursa, std::size_t n)
{
    geometrie::Punct* nou = n ? new geometrie::Punct[n] : nullptr;
    std::copy(sursa, sursa + n, nou);
    return nou;
}
} // namespace

namespace geometrie {

Poligon::Poligon(std::string nume, std::initializer_list<Punct> varfuri)
    : Forma(std::move(nume)),
      varfuri_(copiazaVarfuri(varfuri.begin(), varfuri.size())),
      n_(varfuri.size())
{
    std::cout << "  [ctor]     Poligon " << nume_ << " cu " << n_ << " varfuri\n";
}

Poligon::~Poligon()
{
    std::cout << "    ~Poligon(" << (nume_.empty() ? "<obiect mutat>" : nume_) << ")\n";
    delete[] varfuri_;            // delete[] pe nullptr (obiect mutat) e sigur
}

// ---- COPY constructor: obiect NOU, copie ADÂNCĂ (alt tablou pe heap) ----
Poligon::Poligon(const Poligon& alt)
    : Forma(alt),                                   // copiem și partea de bază
      varfuri_(copiazaVarfuri(alt.varfuri_, alt.n_)),
      n_(alt.n_)
{
    std::cout << "  [copy ctor] copie a lui " << alt.nume_ << '\n';
}

// ---- MOVE constructor: "fură" tabloul, sursa rămâne goală ----
Poligon::Poligon(Poligon&& alt) noexcept
    : Forma(std::move(alt)),                        // mută numele
      varfuri_(alt.varfuri_),
      n_(alt.n_)
{
    alt.varfuri_ = nullptr;                         // sursa nu mai deține nimic
    alt.n_ = 0;
    std::cout << "  [move ctor] " << nume_ << " (tabloul a fost preluat, nu copiat)\n";
}

// ---- COPY assignment: obiectul EXISTĂ deja => eliberăm ce avea ----
Poligon& Poligon::operator=(const Poligon& alt)
{
    std::cout << "  [copy =]   " << nume_ << " = " << alt.nume_;
    if (this == &alt) {                             // auto-atribuire: p = p
        std::cout << "  -> auto-atribuire, nu fac nimic\n";
        return *this;
    }
    std::cout << '\n';

    Punct* nou = copiazaVarfuri(alt.varfuri_, alt.n_);  // 1) întâi alocăm
    delete[] varfuri_;                                   // 2) apoi eliberăm vechiul
    varfuri_ = nou;                                      //    (dacă new aruncă,
    n_ = alt.n_;                                         //    *this rămâne intact)

    Forma::operator=(alt);                          // copiem și partea de bază
    return *this;                                   // permite a = b = c
}

// ---- MOVE assignment: eliberăm ce aveam și "furăm" de la sursă ----
Poligon& Poligon::operator=(Poligon&& alt) noexcept
{
    std::cout << "  [move =]   " << nume_ << " = std::move(" << alt.nume_ << ")\n";
    if (this == &alt) return *this;

    delete[] varfuri_;
    varfuri_ = alt.varfuri_;
    n_ = alt.n_;
    alt.varfuri_ = nullptr;
    alt.n_ = 0;

    Forma::operator=(std::move(alt));
    return *this;
}

Poligon& Poligon::operator+=(const Punct& p)
{
    Punct* nou = new Punct[n_ + 1];
    std::copy(varfuri_, varfuri_ + n_, nou);
    nou[n_] = p;
    delete[] varfuri_;
    varfuri_ = nou;
    ++n_;
    return *this;                                   // permite (p += a) += b
}

Punct& Poligon::operator[](std::size_t i)
{
    if (i >= n_) throw std::out_of_range("Poligon: index invalid");
    return varfuri_[i];
}

const Punct& Poligon::operator[](std::size_t i) const
{
    if (i >= n_) throw std::out_of_range("Poligon: index invalid");
    return varfuri_[i];
}

bool Poligon::operator==(const Poligon& alt) const
{
    return n_ == alt.n_ && std::equal(varfuri_, varfuri_ + n_, alt.varfuri_);
}

bool Poligon::operator!=(const Poligon& alt) const { return !(*this == alt); }

double Poligon::arie() const
{
    double s = 0;                                   // formula lui Gauss (shoelace)
    for (std::size_t i = 0; i < n_; ++i) {
        const Punct& a = varfuri_[i];
        const Punct& b = varfuri_[(i + 1) % n_];
        s += a.x * b.y - b.x * a.y;
    }
    return std::abs(s) / 2;
}

double Poligon::perimetru() const
{
    double p = 0;
    for (std::size_t i = 0; i < n_; ++i)
        p += util::distanta(varfuri_[i], varfuri_[(i + 1) % n_]);
    return p;
}

void Poligon::deseneaza(std::ostream& os) const
{
    os << "/\\ varfuri:";
    for (std::size_t i = 0; i < n_; ++i) os << ' ' << varfuri_[i];
}

} // namespace geometrie
