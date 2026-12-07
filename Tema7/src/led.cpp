#include "led.h"

#include <iostream>
#include <utility>

namespace planificator {

Led::Led(std::string culoare) : culoare_(std::move(culoare))
{
    std::cout << "  [Led " << culoare_ << " creat]\n";
}

Led::~Led() { std::cout << "  [Led " << culoare_ << " distrus]\n"; }

void Led::comuta() { aprins_ = !aprins_; }

} // namespace planificator