#pragma once

#include "forma.h"
#include "punct.h"

#include <cstddef>
#include <initializer_list>

namespace geometrie {

// Subclasa 3: are memorie pe HEAP (vârfurile) => are nevoie de toate cele 5:
// destructor, copy ctor, copy =, move ctor, move =.
// NU suprascrie tip() => folosește implementarea din Forma.
class Poligon : public Forma {
public:
    Poligon(std::string nume, std::initializer_list<Punct> varfuri);
    ~Poligon() override;

    Poligon(const Poligon& alt);                 // copy constructor
    Poligon(Poligon&& alt) noexcept;             // move constructor
    Poligon& operator=(const Poligon& alt);      // copy assignment operator
    Poligon& operator=(Poligon&& alt) noexcept;  // move assignment operator

    Poligon& operator+=(const Punct& p);          // adaugă un vârf
    Punct& operator[](std::size_t i);             // acces la vârf (modificabil)
    const Punct& operator[](std::size_t i) const; // acces pe obiect const
    bool operator==(const Poligon& alt) const;    // aceleași vârfuri?
    bool operator!=(const Poligon& alt) const;

    std::size_t numarVarfuri() const { return n_; }

    double arie() const override;
    double perimetru() const override;
    void deseneaza(std::ostream& os) const override;

private:
    Punct* varfuri_;      // tablou alocat cu new[]
    std::size_t n_;
};

} // namespace geometrie
