#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <mutex>
#include <string>
#include <cstdlib>

#include "DiningTable.h"

using namespace std;

// Mutex para proteger la salida en consola
mutex coutMutex;

// Variable global para controlar cuándo detener la simulación
atomic<bool> running(true);

// Convierte estado a string corto
string shortState(PhilosopherState state) {
    switch (state) {
        case PhilosopherState::THINKING: return "THINKING";
        case PhilosopherState::HUNGRY:   return "HUNGRY  ";
        case PhilosopherState::EATING:   return "EATING  ";
        default:                         return "UNKNOWN ";
    }
}

// Tiempo aleatorio
int randomBetween(int minMs, int maxMs, mt19937& rng) {
    uniform_int_distribution<int> dist(minMs, maxMs);
    return dist(rng);
}

// Texto para estado del tenedor
string forkState(int owner) {
    if (owner == -1) return "FREE";
    return "P" + to_string(owner);
}

// Dibujo ASCII de la mesa
void drawAsciiTable(DiningTable& table, int n, int elapsedSeconds) {
    vector<PhilosopherState> states = table.getAllStates();
    vector<int> forkOwners = table.getForkOwners();
    vector<int> eatCounts = table.getEatCounts();

#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif

    lock_guard<mutex> lock(coutMutex);

    cout << "============================================================\n";
    cout << "              DINING PHILOSOPHERS SIMULATION\n";
    cout << "============================================================\n";
    cout << "Elapsed time: " << elapsedSeconds << " s\n\n";

    // Vista fija para 5 filosofos
    if (n == 5) {
        cout << "                         [P0: " << shortState(states[0]) << "]\n";
        cout << "                              F0: " << forkState(forkOwners[0]) << "\n\n";

        cout << "        [P4: " << shortState(states[4]) << "]"
             << "                 "
             << "[P1: " << shortState(states[1]) << "]\n";
        cout << "             F4: " << forkState(forkOwners[4])
             << "                              "
             << "F1: " << forkState(forkOwners[1]) << "\n\n";

        cout << "                    ========= TABLE =========\n\n";

        cout << "        [P3: " << shortState(states[3]) << "]"
             << "                 "
             << "[P2: " << shortState(states[2]) << "]\n";
        cout << "             F3: " << forkState(forkOwners[3])
             << "                              "
             << "F2: " << forkState(forkOwners[2]) << "\n\n";
    }

    cout << "------------------------------------------------------------\n";
    cout << "DETAILS\n";
    cout << "------------------------------------------------------------\n";

    for (int i = 0; i < n; i++) {
        cout << "Philosopher " << i
             << " | State: " << shortState(states[i])
             << " | Times eaten: " << eatCounts[i] << "\n";
    }

    cout << "\nForks:\n";
    for (int i = 0; i < n; i++) {
        cout << "Fork " << i << " -> " << forkState(forkOwners[i]) << "\n";
    }

    cout << "\nLegend:\n";
    cout << "THINKING = pensando\n";
    cout << "HUNGRY   = esperando tenedores\n";
    cout << "EATING   = comiendo\n";

    cout << "\n============================================================\n";
    cout << "Presiona Enter para continuar...";
    cin.get();   // espera hasta que el usuario presione Enter
}

// Función que ejecuta un filósofo
void PhilosopherTask(DiningTable& table, int id) {
    random_device rd;
    mt19937 rng(rd() + id);

    while (running.load()) {
        // Pensar
        int thinkTime = randomBetween(2500, 5000, rng);
        this_thread::sleep_for(chrono::milliseconds(thinkTime));

        if (!running.load()) {
            break;
        }

        // Intentar comer
        table.takeForks(id);

        if (!running.load()) {
            table.putForks(id);
            break;
        }

        // Comer
        int eatTime = randomBetween(2000, 3500, rng);
        this_thread::sleep_for(chrono::milliseconds(eatTime));

        // Soltar tenedores
        table.putForks(id);
    }

    lock_guard<mutex> lock(coutMutex);
    cout << "Philosopher " << id << " thread finished\n";
}

int main() {
    int numPhilosophers = 5;
    DiningTable table(numPhilosophers);

    vector<thread> philosophers;

    for (int i = 0; i < numPhilosophers; ++i) {
        philosophers.emplace_back(PhilosopherTask, ref(table), i);
    }

    const int simulationSeconds = 30;
    const int refreshMs = 1000;
    const int totalSteps = (simulationSeconds * 1000) / refreshMs;

    for (int step = 0; step < totalSteps; step++) {
        this_thread::sleep_for(chrono::milliseconds(refreshMs));
        int elapsedSeconds = (step * refreshMs) / 1000;
        drawAsciiTable(table, numPhilosophers, elapsedSeconds);
    }

    running.store(false);
    table.notifyAll();

    for (auto& t : philosophers) {
        if (t.joinable()) {
            t.join();
        }
    }

    drawAsciiTable(table, numPhilosophers, simulationSeconds);

    cout << "\nSimulation finished.\n";
    return 0;
}
