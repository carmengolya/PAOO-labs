#pragma once

#include <chrono>
#include <mutex>
#include <string>

namespace planificator {

// Jurnal (log) folosit din mai multe fire în același timp.
// Fără mutex, mesajele de la fire diferite s-ar amesteca pe ecran.
// Se partajează între fire prin std::shared_ptr<Jurnal>.
class Jurnal {
public:
    Jurnal();
    ~Jurnal();

    void scrie(const std::string& cine, const std::string& mesaj);

private:
    std::mutex mtx_;
    std::chrono::steady_clock::time_point start_;
};

} // namespace planificator
