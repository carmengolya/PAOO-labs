#include "forma.h"

#include <utility>

namespace geometrie {

Forma::Forma(std::string nume) : nume_(std::move(nume)) {}

Forma::~Forma()
{
    std::cout << "    ~Forma(" << (nume_.empty() ? "<obiect mutat>" : nume_) << ")\n";
}

std::string Forma::tip() const { return "forma"; }

void Forma::descriere(std::ostream& os) const
{
    // tip(), arie(), perimetru() sunt virtuale => apelul se decide la RULARE
    os << tip() << " \"" << nume_ << "\": arie = " << arie()
       << ", perimetru = " << perimetru();
}

bool operator<(const Forma& a, const Forma& b) { return a.arie() < b.arie(); }

std::ostream& operator<<(std::ostream& os, const Forma& f)
{
    f.descriere(os);
    return os;
}

} // namespace geometrie
