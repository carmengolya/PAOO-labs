#include "planificator.h"

#include <iostream>
#include <utility>

namespace planificator {

namespace {
const char* text(Stare s)
{
    switch (s) {
    case Stare::Blocat:    return "Blocat";
    case Stare::Gata:      return "Gata";
    case Stare::Suspendat: return "Suspendat";
    }
    return "?";
}
} // namespace

// ------------------------------- Task ---------------------------------------

Task::Task(std::string n, unsigned p, std::function<void()> f, Stare s)
    : nume(std::move(n)), perioada(p), functie(std::move(f)), stare(s) {}

Task::~Task() { std::cout << "  [Task " << nume << " distrus]\n"; }

// ---------------------------- Planificator ----------------------------------

Planificator::Planificator(std::chrono::milliseconds tick, std::shared_ptr<Jurnal> jurnal)
    : tick_(tick), jurnal_(std::move(jurnal)) {}

Planificator::~Planificator()
{
    opreste();   // RAII: un std::thread neoprit (joinable) la distrugere => std::terminate
}

void Planificator::adaugaTask(std::unique_ptr<Task> task)
{
    std::lock_guard<std::mutex> lock(mtx_);
    jurnal_->scrie("main", "adaug task-ul " + task->nume + " (" + text(task->stare) + ")");
    taskuri_.push_back(std::move(task));               // unique_ptr se MUTĂ, nu se copiază
}

void Planificator::porneste()
{
    ruleaza_ = true;
    timer_ = std::thread(&Planificator::buclaTimer, this);
    executie_ = std::thread(&Planificator::buclaExecutie, this);
    jurnal_->scrie("main", "planificator pornit (2 fire: timer + executie)");
}

void Planificator::opreste()
{
    if (!ruleaza_.exchange(false)) return;             // deja oprit
    gata_.release();                                   // trezim firul de execuție ca să iasă
    if (timer_.joinable()) timer_.join();
    if (executie_.joinable()) executie_.join();
    jurnal_->scrie("main", "planificator oprit (join pe ambele fire)");
}

void Planificator::suspenda(const std::string& nume)
{
    std::lock_guard<std::mutex> lock(mtx_);
    if (Task* t = cauta(nume)) {
        t->stare = Stare::Suspendat;
        jurnal_->scrie("main", nume + " -> Suspendat");
    }
}

void Planificator::reia(const std::string& nume)
{
    std::lock_guard<std::mutex> lock(mtx_);
    if (Task* t = cauta(nume)) {
        t->stare = Stare::Blocat;
        t->contor = 0;
        jurnal_->scrie("main", nume + " -> Blocat (reluat)");
    }
}

void Planificator::raport() const
{
    std::lock_guard<std::mutex> lock(mtx_);
    for (const auto& t : taskuri_)
        std::cout << "    " << t->nume << ": " << t->executari << " executari, stare "
                  << text(t->stare) << '\n';
}

Task* Planificator::cauta(const std::string& nume)
{
    for (auto& t : taskuri_)
        if (t->nume == nume) return t.get();           // get(): pointer care NU deține
    return nullptr;
}

// Firul TIMER (~ OS_TaskTimer): la fiecare tick numără perioada fiecărui task
void Planificator::buclaTimer()
{
    while (ruleaza_) {
        std::this_thread::sleep_for(tick_);

        std::lock_guard<std::mutex> lock(mtx_);
        for (auto& t : taskuri_) {
            if (t->stare == Stare::Suspendat) continue;
            if (++t->contor >= t->perioada) {
                t->contor = 0;
                if (t->stare == Stare::Blocat) {
                    t->stare = Stare::Gata;
                    coadaGata_.push_back(t.get());
                    gata_.release();                   // semnal: încă un task Gata
                }
            }
        }
    }
}

// Firul EXECUȚIE (~ OS_TaskExecution): execută task-urile Gata în ordine FIFO
void Planificator::buclaExecutie()
{
    while (true) {
        gata_.acquire();                               // doarme până apare un task Gata
        if (!ruleaza_) break;

        Task* t = nullptr;
        {
            std::lock_guard<std::mutex> lock(mtx_);
            t = coadaGata_.front();
            coadaGata_.pop_front();
            if (t->stare != Stare::Gata) continue;     // a fost suspendat între timp
        }

        t->functie();                                  // FĂRĂ mutex: task-ul poate dura

        std::lock_guard<std::mutex> lock(mtx_);
        ++t->executari;
        if (t->stare == Stare::Gata) t->stare = Stare::Blocat;
    }
}

} // namespace planificator