#include "cerc.h"

#include <utility>

// Namespace ANONIM: PI este vizibil DOAR în acest fișier .cpp
// (echivalentul modern al lui "static" pentru variabile globale)
namespace {
constexpr double PI = 3.14159265358979;
}

namespace geometrie {

Cerc::Cerc(std::string nume, Punct centru, double raza)
    : Forma(std::move(nume)), centru_(centru), raza_(raza) {}   // întâi baza

Cerc::~Cerc() { std::cout << "    ~Cerc(" << nume_ << ")\n"; }

double Cerc::arie() const { return PI * raza_ * raza_; }
double Cerc::perimetru() const { return 2 * PI * raza_; }
std::string Cerc::tip() const { return "cerc"; }

void Cerc::deseneaza(std::ostream& os) const
{
    os << "O  centru " << centru_ << ", raza " << raza_;
}

} // namespace geometrie
