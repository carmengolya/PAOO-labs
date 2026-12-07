#pragma once

#include "jurnal.h"
#include "semafor.h"

#include <atomic>
#include <chrono>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace planificator {

// Stările unui task, ca în avr-simple-scheduler (Feri):
//   Blocat    -> așteaptă să-i vină rândul (timer-ul îi numără perioada)
//   Gata      -> perioada a expirat, așteaptă să fie executat
//   Suspendat -> dezactivat, timer-ul îl ignoră
enum class Stare { Blocat, Gata, Suspendat };

struct Task {
    Task(std::string nume, unsigned perioada, std::function<void()> functie,
         Stare stareInitiala = Stare::Blocat);
    ~Task();

    std::string nume;
    unsigned perioada;             // la câte tick-uri se execută
    std::function<void()> functie; // ce face task-ul
    Stare stare;
    unsigned contor = 0;           // tick-uri numărate de timer
    unsigned executari = 0;
};

// -----------------------------------------------------------------------------
// Varianta C++ cu fire de execuție a lui avr-simple-scheduler:
//   OS_TaskCreate()    -> adaugaTask()
//   OS_TaskTimer()     -> firul "timer"   (în AVR: întreruperea de timer)
//   OS_TaskExecution() -> firul "executie" (în AVR: bucla din main)
// Cele două fire comunică printr-un SEMAFOR: timer-ul face release() pentru
// fiecare task devenit Gata, iar firul de execuție face acquire() și doarme
// cât timp nu e nimic de executat (nu consumă procesor degeaba).
// -----------------------------------------------------------------------------
class Planificator {
public:
    Planificator(std::chrono::milliseconds tick, std::shared_ptr<Jurnal> jurnal);
    ~Planificator();                                   // oprește și face join (RAII)

    Planificator(const Planificator&) = delete;        // deține fire și mutex-uri
    Planificator& operator=(const Planificator&) = delete;

    void adaugaTask(std::unique_ptr<Task> task);       // preia PROPRIETATEA task-ului
    void porneste();
    void opreste();
    void suspenda(const std::string& nume);
    void reia(const std::string& nume);
    void raport() const;

private:
    void buclaTimer();
    void buclaExecutie();
    Task* cauta(const std::string& nume);              // apelată cu mtx_ blocat

    std::chrono::milliseconds tick_;
    std::shared_ptr<Jurnal> jurnal_;

    std::vector<std::unique_ptr<Task>> taskuri_;       // proprietarul task-urilor
    std::deque<Task*> coadaGata_;                      // FIFO; pointeri care NU dețin

    mutable std::mutex mtx_;                           // protejează task-urile și coada
    Semafor gata_{0};                                  // câte task-uri sunt Gata
    std::atomic<bool> ruleaza_{false};

    std::thread timer_;
    std::thread executie_;
};

} // namespace planificator