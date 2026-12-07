#include "punct.h"

#include <cmath>

namespace geometrie {

Punct operator+(const Punct& a, const Punct& b) { return {a.x + b.x, a.y + b.y}; }
Punct operator-(const Punct& a, const Punct& b) { return {a.x - b.x, a.y - b.y}; }

bool operator==(const Punct& a, const Punct& b) { return a.x == b.x && a.y == b.y; }
bool operator!=(const Punct& a, const Punct& b) { return !(a == b); }   // refolosim ==

std::ostream& operator<<(std::ostream& os, const Punct& p)
{
    return os << '(' << p.x << ", " << p.y << ')';   // returnăm os => cout << a << b
}

} // namespace geometrie

// Definire cu numele complet al namespace-ului imbricat (C++17)
namespace geometrie::util {

double distanta(const Punct& a, const Punct& b)
{
    const Punct d = b - a;                  // folosim operator- de mai sus
    return std::sqrt(d.x * d.x + d.y * d.y);
}

} // namespace geometrie::util
