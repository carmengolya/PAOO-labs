#pragma once

#include <string>

namespace planificator {

// Un LED simulat (în proiectul lui Feri, fiecare task aprinde/stinge un LED).
class Led {
public:
    explicit Led(std::string culoare);
    ~Led();

    void comuta();                  // aprins <-> stins
    bool aprins() const { return aprins_; }
    const std::string& culoare() const { return culoare_; }

private:
    std::string culoare_;
    bool aprins_ = false;
};

} // namespace planificator