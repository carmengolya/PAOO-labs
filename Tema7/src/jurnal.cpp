#include "jurnal.h"

#include <iomanip>
#include <iostream>

namespace planificator {

Jurnal::Jurnal() : start_(std::chrono::steady_clock::now())
{
    std::cout << "  [Jurnal creat]\n";
}

Jurnal::~Jurnal() { std::cout << "  [Jurnal distrus: ultimul shared_ptr a disparut]\n"; }

void Jurnal::scrie(const std::string& cine, const std::string& mesaj)
{
    using namespace std::chrono;
    const auto ms = duration_cast<milliseconds>(steady_clock::now() - start_).count();

    std::lock_guard<std::mutex> lock(mtx_);   // RAII: lock aici, unlock la '}'
    std::cout << "  [" << std::setw(5) << ms << " ms] " << std::left << std::setw(10)
              << cine << std::right << ' ' << mesaj << '\n';
}

} // namespace planificator
