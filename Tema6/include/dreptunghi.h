#pragma once

#include "forma.h"
#include "punct.h"

namespace geometrie {

// Subclasa 2: suprascrie tot, inclusiv tip()
class Dreptunghi : public Forma {
public:
    Dreptunghi(std::string nume, Punct stangaJos, double latime, double inaltime);
    ~Dreptunghi() override;

    double arie() const override;
    double perimetru() const override;
    std::string tip() const override;
    void deseneaza(std::ostream& os) const override;

private:
    Punct stangaJos_;
    double latime_;
    double inaltime_;
};

} // namespace geometrie
