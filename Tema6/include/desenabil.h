#pragma once

#include <iostream>

namespace geometrie {

// INTERFAȚĂ: în C++ nu există cuvântul "interface".
// O interfață = clasă care are DOAR funcții pur virtuale (= 0)
// + destructor virtual, fără date membre.
class IDesenabil {
public:
    virtual ~IDesenabil() = default;
    virtual void deseneaza(std::ostream& os) const = 0;
};

} // namespace geometrie
