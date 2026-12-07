#pragma once

#include "forma.h"
#include "punct.h"

namespace geometrie {

// Subclasa 1: suprascrie TOATE funcțiile virtuale, inclusiv tip()
class Cerc : public Forma {
public:
    Cerc(std::string nume, Punct centru, double raza);
    ~Cerc() override;

    double arie() const override;
    double perimetru() const override;
    std::string tip() const override;
    void deseneaza(std::ostream& os) const override;   // din interfața IDesenabil

private:
    Punct centru_;
    double raza_;
};

} // namespace geometrie
