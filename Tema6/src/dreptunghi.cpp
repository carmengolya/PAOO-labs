#include "dreptunghi.h"

#include <utility>

namespace geometrie {

Dreptunghi::Dreptunghi(std::string nume, Punct stangaJos, double latime, double inaltime)
    : Forma(std::move(nume)), stangaJos_(stangaJos), latime_(latime), inaltime_(inaltime) {}

Dreptunghi::~Dreptunghi() { std::cout << "    ~Dreptunghi(" << nume_ << ")\n"; }

double Dreptunghi::arie() const { return latime_ * inaltime_; }
double Dreptunghi::perimetru() const { return 2 * (latime_ + inaltime_); }
std::string Dreptunghi::tip() const { return "dreptunghi"; }

void Dreptunghi::deseneaza(std::ostream& os) const
{
    os << "[] colt " << stangaJos_ << ", " << latime_ << " x " << inaltime_;
}

} // namespace geometrie
