#pragma once

#include <condition_variable>
#include <mutex>

namespace planificator {

// -----------------------------------------------------------------------------
// Semafor cu numărare (counting semaphore), construit din mutex + condition_variable.
// Are aceeași interfață ca std::counting_semaphore din C++20:
//   acquire()  -> dacă contorul e 0, AȘTEAPTĂ; apoi contor--   ("P" / wait)
//   release()  -> contor++ și trezește un fir care așteaptă      ("V" / signal)
// -----------------------------------------------------------------------------
class Semafor {
public:
    explicit Semafor(int valoareInitiala = 0);

    Semafor(const Semafor&) = delete;              // un semafor nu se copiază
    Semafor& operator=(const Semafor&) = delete;

    void acquire();
    bool try_acquire();                            // nu așteaptă: true dacă a reușit
    void release();

private:
    std::mutex mtx_;
    std::condition_variable cv_;
    int contor_;
};

// -----------------------------------------------------------------------------
// GardaSemafor: RAII pentru semafor (ca std::lock_guard pentru mutex).
//   constructor -> acquire()
//   destructor  -> release()   (garantat, chiar și la return devreme / excepție)
// -----------------------------------------------------------------------------
class GardaSemafor {
public:
    explicit GardaSemafor(Semafor& s);
    ~GardaSemafor();

    GardaSemafor(const GardaSemafor&) = delete;    // altfel s-ar face release() de 2 ori
    GardaSemafor& operator=(const GardaSemafor&) = delete;

private:
    Semafor& semafor_;
};

} // namespace planificator