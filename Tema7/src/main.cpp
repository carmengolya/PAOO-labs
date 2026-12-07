#include "jurnal.h"
#include "led.h"
#include "planificator.h"
#include "semafor.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;   // permite 100ms, 1s etc.
namespace pl = planificator;

static void titlu(const char* t)
{
    std::cout << "\n==================== " << t << " ====================\n";
}

// =============================================================================
//  1) FIRE DE EXECUȚIE ȘI SEMAFOARE
// =============================================================================
static void demoFireSiSemafoare()
{
    titlu("1. Fire de executie si semafoare");

    auto jurnal = std::make_shared<pl::Jurnal>();

    std::cout << "\n-- 1a) std::thread + join --\n";
    std::vector<std::thread> fire;
    for (int i = 1; i <= 3; ++i) {
        // Fiecare fir primește o copie a lui i și a shared_ptr-ului jurnal
        fire.emplace_back([i, jurnal] {
            jurnal->scrie("fir " + std::to_string(i), "pornit, lucrez " + std::to_string(i * 100) + " ms");
            std::this_thread::sleep_for(i * 100ms);
            jurnal->scrie("fir " + std::to_string(i), "gata");
        });
    }
    for (auto& f : fire) f.join();          // main așteaptă terminarea tuturor
    jurnal->scrie("main", "toate firele s-au terminat (join)");

    std::cout << "\n-- 1b) Ordine impusa cu 2 semafoare: ping -> pong -> ping ... --\n";
    pl::Semafor randPing(1);                // ping începe (valoare 1)
    pl::Semafor randPong(0);                // pong așteaptă (valoare 0)

    std::thread ping([&] {
        for (int i = 1; i <= 3; ++i) {
            randPing.acquire();             // aștept rândul meu
            jurnal->scrie("ping", "ping " + std::to_string(i));
            randPong.release();             // îi dau rândul lui pong
        }
    });
    std::thread pong([&] {
        for (int i = 1; i <= 3; ++i) {
            randPong.acquire();
            jurnal->scrie("pong", "pong " + std::to_string(i));
            randPing.release();
        }
    });
    ping.join();
    pong.join();
}

// =============================================================================
//  2) MUTEX-URI ȘI SEMAFOARE RAII
// =============================================================================
static int contorFaraMutex = 0;
static int contorCuMutex = 0;
static std::mutex mtxContor;

static void demoMutexRaii()
{
    titlu("2. Mutex-uri si semafoare RAII");

    std::cout << "\n-- 2a) 4 fire x 200000 incrementari pe aceeasi variabila --\n";
    auto ruleaza4Fire = [](auto functie) {
        std::vector<std::thread> fire;
        for (int i = 0; i < 4; ++i) fire.emplace_back(functie);
        for (auto& f : fire) f.join();
    };

    ruleaza4Fire([] {
        for (int i = 0; i < 200000; ++i)
            ++contorFaraMutex;                          // DATA RACE: citire-modificare-scriere
    });                                                 // neprotejată (comportament nedefinit)
    ruleaza4Fire([] {
        for (int i = 0; i < 200000; ++i) {
            std::lock_guard<std::mutex> lock(mtxContor); // lock în constructor
            ++contorCuMutex;
        }                                               // unlock în destructor
    });
    std::cout << "  asteptat:         800000\n"
              << "  fara mutex:       " << contorFaraMutex << "   <- se pierd incrementari\n"
              << "  cu lock_guard:    " << contorCuMutex << '\n';

    std::cout << "\n-- 2b) Exceptie in timp ce mutex-ul e blocat --\n";
    std::mutex m;
    try {
        m.lock();                                       // lock MANUAL
        throw std::runtime_error("eroare");
        m.unlock();                                     // nu se mai ajunge aici!
    } catch (const std::exception&) {}
    std::cout << "  lock()/unlock() manual: mutex liber dupa exceptie? "
              << (m.try_lock() ? "da" : "NU -> alt fir ar astepta la infinit (deadlock)") << '\n';
    m.unlock();                                         // curățăm pentru demo

    try {
        std::lock_guard<std::mutex> lock(m);            // RAII
        throw std::runtime_error("eroare");
    } catch (const std::exception&) {}                  // ~lock_guard a rulat la aruncare
    const bool liber = m.try_lock();
    std::cout << "  std::lock_guard:        mutex liber dupa exceptie? "
              << (liber ? "da" : "nu") << '\n';
    if (liber) m.unlock();

    std::cout << "\n-- 2c) Semafor RAII: parcare cu 2 locuri, 5 masini --\n";
    auto jurnal = std::make_shared<pl::Jurnal>();
    pl::Semafor locuri(2);
    std::atomic<int> ocupate{0};
    std::atomic<int> maxim{0};

    std::vector<std::thread> masini;
    for (int i = 1; i <= 5; ++i) {
        masini.emplace_back([&, i] {
            const std::string cine = "masina " + std::to_string(i);
            pl::GardaSemafor garda(locuri);             // acquire(): aștept un loc liber
            const int acum = ++ocupate;
            int m = maxim;
            while (acum > m && !maxim.compare_exchange_weak(m, acum)) {}
            jurnal->scrie(cine, "a parcat (ocupate: " + std::to_string(acum) + "/2)");
            std::this_thread::sleep_for(100ms);
            --ocupate;
            jurnal->scrie(cine, "pleaca");
        });                                             // ~GardaSemafor -> release()
    }
    for (auto& t : masini) t.join();
    std::cout << "  maxim de masini parcate simultan: " << maxim << " (limita semaforului)\n";
}

// =============================================================================
//  3) POINTERI RAII (SMART POINTERS)
// =============================================================================
static void demoSmartPointers()
{
    titlu("3. Smart pointers");

    std::cout << "\n-- 3a) std::unique_ptr: un singur proprietar --\n";
    {
        std::unique_ptr<pl::Led> a = std::make_unique<pl::Led>("albastru");
#ifdef DEMO_COPIERE_UNIQUE_PTR
        std::unique_ptr<pl::Led> copie = a;             // EROARE: copy ctor e = delete
#endif
        std::unique_ptr<pl::Led> b = std::move(a);      // proprietatea se MUTĂ
        std::cout << "  dupa move: a " << (a ? "detine LED-ul" : "este nullptr")
                  << ", b detine LED-ul " << b->culoare() << '\n';
        std::cout << "  iesim din bloc -> ~unique_ptr face delete automat:\n";
    }

    std::cout << "\n-- 3b) std::shared_ptr: proprietate comuna (contor de referinte) --\n";
    std::shared_ptr<pl::Led> alb = std::make_shared<pl::Led>("alb");
    std::cout << "  use_count = " << alb.use_count() << '\n';
    {
        std::shared_ptr<pl::Led> altul = alb;           // copie => contor++
        std::cout << "  dupa copiere: use_count = " << alb.use_count() << '\n';
    }                                                   // altul dispare => contor--
    std::cout << "  dupa iesirea copiei din scope: use_count = " << alb.use_count() << '\n';

    std::cout << "\n-- 3c) std::weak_ptr: observa fara sa detina --\n";
    std::weak_ptr<pl::Led> observator = alb;
    std::cout << "  use_count = " << alb.use_count() << " (weak_ptr nu il creste)\n";
    if (auto p = observator.lock())                     // shared_ptr temporar, dacă mai există
        std::cout << "  lock(): LED-ul " << p->culoare() << " inca exista\n";
    alb.reset();                                        // ultimul shared_ptr => delete
    std::cout << "  dupa reset(): expired() = " << std::boolalpha << observator.expired() << '\n';
}

// =============================================================================
//  4) APLICAȚIA: planificatorul lui Feri (avr-simple-scheduler) cu fire
// =============================================================================
static void demoPlanificator()
{
    titlu("4. Planificator de task-uri (avr-simple-scheduler cu fire)");

    auto jurnal = std::make_shared<pl::Jurnal>();
    auto verde  = std::make_shared<pl::Led>("verde");
    auto galben = std::make_shared<pl::Led>("galben");
    auto rosu   = std::make_shared<pl::Led>("rosu");

    pl::Planificator planificator(100ms, jurnal);       // 1 tick = 100 ms

    // Task-ul verde PARTAJEAZĂ LED-ul (shared_ptr capturat prin copie)
    auto taskVerde = std::make_unique<pl::Task>("verde", 5, [verde, jurnal] {
        verde->comuta();
        jurnal->scrie("task", std::string("LED verde ") + (verde->aprins() ? "aprins" : "stins"));
    });
    auto taskGalben = std::make_unique<pl::Task>("galben", 10, [galben, jurnal] {
        galben->comuta();
        jurnal->scrie("task", std::string("LED galben ") + (galben->aprins() ? "aprins" : "stins"));
    });
    // Task-ul roșu doar OBSERVĂ LED-ul (weak_ptr), pornește Suspendat ca în demo-ul lui Feri
    std::weak_ptr<pl::Led> rosuObservat = rosu;
    auto taskRosu = std::make_unique<pl::Task>("rosu", 3, [rosuObservat, jurnal] {
        if (auto led = rosuObservat.lock()) {
            led->comuta();
            jurnal->scrie("task", std::string("LED rosu ") + (led->aprins() ? "aprins" : "stins"));
        } else {
            jurnal->scrie("task", "LED rosu nu mai exista (weak_ptr expirat)");
        }
    }, pl::Stare::Suspendat);

    std::cout << "  use_count: verde = " << verde.use_count()
              << " (main + lambda), rosu = " << rosu.use_count() << " (doar main)\n";

    planificator.adaugaTask(std::move(taskVerde));      // unique_ptr mutat în planificator
    planificator.adaugaTask(std::move(taskGalben));
    planificator.adaugaTask(std::move(taskRosu));
    std::cout << "  dupa adaugare, taskVerde din main este "
              << (taskVerde ? "valid" : "nullptr (proprietatea e la planificator)") << '\n';

    planificator.porneste();
    std::this_thread::sleep_for(1050ms);

    planificator.reia("rosu");
    std::this_thread::sleep_for(650ms);

    rosu.reset();                                       // main renunță la LED-ul roșu
    jurnal->scrie("main", "rosu.reset() -> LED-ul rosu a fost distrus");
    std::this_thread::sleep_for(350ms);

    planificator.opreste();
    std::cout << "\n  Raport:\n";
    planificator.raport();
    std::cout << "\n  Iesire din functie -> destructori in ordine inversa:\n";
}

int main()
{
    std::cout << std::unitbuf;

    demoFireSiSemafoare();
    demoMutexRaii();
    demoSmartPointers();
    demoPlanificator();

    std::cout << "\nGata.\n";
    return 0;
}