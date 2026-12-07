#include "semafor.h"

namespace planificator {

Semafor::Semafor(int valoareInitiala) : contor_(valoareInitiala) {}

void Semafor::acquire()
{
    // unique_lock (nu lock_guard): wait() trebuie să poată debloca mutex-ul
    // cât timp firul doarme și să-l reblocheze când se trezește.
    std::unique_lock<std::mutex> lock(mtx_);
    cv_.wait(lock, [this] { return contor_ > 0; });   // predicatul evită "spurious wakeups"
    --contor_;
}                                                      // ~unique_lock -> unlock

bool Semafor::try_acquire()
{
    std::lock_guard<std::mutex> lock(mtx_);
    if (contor_ == 0) return false;
    --contor_;
    return true;
}

void Semafor::release()
{
    {
        std::lock_guard<std::mutex> lock(mtx_);
        ++contor_;
    }                       // eliberăm mutex-ul înainte de notificare
    cv_.notify_one();
}

GardaSemafor::GardaSemafor(Semafor& s) : semafor_(s) { semafor_.acquire(); }
GardaSemafor::~GardaSemafor() { semafor_.release(); }

} // namespace planificator