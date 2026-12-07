#pragma once

#include <iostream>

namespace geometrie {

// Un punct în plan. Operatorii sunt funcții NE-membre (simetrice: a + b).
struct Punct {
    double x = 0;
    double y = 0;
};

Punct operator+(const Punct& a, const Punct& b);
Punct operator-(const Punct& a, const Punct& b);
bool  operator==(const Punct& a, const Punct& b);
bool  operator!=(const Punct& a, const Punct& b);

// operator<< trebuie să fie ne-membru: în stânga e std::ostream, nu Punct
std::ostream& operator<<(std::ostream& os, const Punct& p);

// Namespace imbricat (sintaxa C++17): geometrie::util
namespace util {
double distanta(const Punct& a, const Punct& b);
}

} // namespace geometrie
