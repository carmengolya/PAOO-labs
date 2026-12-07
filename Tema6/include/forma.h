#pragma once

#include "desenabil.h"

#include <iostream>
#include <string>
#include <utility>

namespace geometrie {

// CLASĂ ABSTRACTĂ: are cel puțin o funcție pur virtuală => nu se poate
// instanția (Forma f; este eroare). Spre deosebire de interfață, are și date
// (nume_) și funcții cu implementare.
class Forma : public IDesenabil {
public:
    explicit Forma(std::string nume);
    ~Forma() override;                       // virtual (moștenit din IDesenabil)

    virtual double arie() const = 0;         // pur virtuală
    virtual double perimetru() const = 0;    // pur virtuală
    virtual std::string tip() const;         // virtuală, dar NU pură: are implementare
                                             // implicită, subclasa POATE s-o suprascrie

    // NE-virtuală: aceeași pentru toate formele, dar apelează funcțiile
    // virtuale => se execută versiunea clasei reale (dynamic binding)
    void descriere(std::ostream& os) const;

    const std::string& nume() const { return nume_; }
    void redenumeste(std::string nume) { nume_ = std::move(nume); }

protected:
    // Copierea/mutarea doar din clasele derivate (evită "slicing" prin Forma&).
    // Trebuie scrise explicit: destructorul declarat de noi oprește generarea
    // automată a operațiilor de mutare.
    Forma(const Forma&) = default;
    Forma(Forma&&) = default;
    Forma& operator=(const Forma&) = default;
    Forma& operator=(Forma&&) = default;

    std::string nume_;
};

// Operatori ne-membri pentru orice formă
bool operator<(const Forma& a, const Forma& b);              // compară ariile
std::ostream& operator<<(std::ostream& os, const Forma& f);  // apelează descriere()

} // namespace geometrie
