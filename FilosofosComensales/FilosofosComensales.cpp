#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <mutex>
#include <string>
#include <cstdlib>
#include <cmath>
#include <algorithm>

#include "DiningTable.h"

using namespace std;

mutex coutMutex;
atomic<bool> running(true);

string shortState(PhilosopherState state) {
    switch (state) {
    case PhilosopherState::THINKING: return "THINK";
    case PhilosopherState::HUNGRY:   return "HUNGRY";
    case PhilosopherState::EATING:   return "EAT";
    default:                         return "UNK";
    }
}

string stateSymbol(PhilosopherState state) {
    switch (state) {
    case PhilosopherState::THINKING: return "T";
    case PhilosopherState::HUNGRY:   return "H";
    case PhilosopherState::EATING:   return "E";
    default:                         return "?";
    }
}

int randomBetween(int minMs, int maxMs, mt19937& rng) {
    uniform_int_distribution<int> dist(minMs, maxMs);
    return dist(rng);
}

string forkState(int owner) {
    if (owner == -1) return "FREE";
    return "P" + to_string(owner);
}

void putText(vector<string>& canvas, int row, int col, const string& text) {
    if (row < 0 || row >= (int)canvas.size()) return;

    for (int i = 0; i < (int)text.size(); i++) {
        int currentCol = col + i;
        if (currentCol >= 0 && currentCol < (int)canvas[row].size()) {
            canvas[row][currentCol] = text[i];
        }
    }
}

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
    cout << "         DINING PHILOSOPHERS SIMULATION - ASCII VIEW\n";
    cout << "============================================================\n";
    cout << "Elapsed time: " << elapsedSeconds << " s\n";
    cout << "Philosophers: " << n << "\n\n";

    // Tamaño dinámico del canvas
    int canvasRows = max(22, n * 3 + 10);
    int canvasCols = max(80, n * 8 + 30);

    vector<string> canvas(canvasRows, string(canvasCols, ' '));

    int centerRow = canvasRows / 2;
    int centerCol = canvasCols / 2;

    double radiusRow = max(5.0, canvasRows * 0.32);
    double radiusCol = max(12.0, canvasCols * 0.28);

    const double PI = 3.14159265358979323846;

    // Dibujar filósofos
    for (int i = 0; i < n; i++) {
        double angle = (-PI / 2.0) + (2.0 * PI * i / n);

        int row = (int)round(centerRow + radiusRow * sin(angle));
        int col = (int)round(centerCol + radiusCol * cos(angle));

        string label = "P" + to_string(i) + "[" + stateSymbol(states[i]) + "]";
        putText(canvas, row, col - (int)label.size() / 2, label);
    }

    // Dibujar tenedores entre filósofos
    double forkRadiusRow = radiusRow * 0.72;
    double forkRadiusCol = radiusCol * 0.72;

    for (int i = 0; i < n; i++) {
        double angle = (-PI / 2.0) + (2.0 * PI * (i - 0.5) / n);

        int row = (int)round(centerRow + forkRadiusRow * sin(angle));
        int col = (int)round(centerCol + forkRadiusCol * cos(angle));

        string label;
        if (forkOwners[i] == -1) {
            label = "F" + to_string(i) + "[ ]";
        }
        else {
            label = "F" + to_string(i) + "[X]";
        }

        putText(canvas, row, col - (int)label.size() / 2, label);
    }

    // Dibujar mesa al centro
    putText(canvas, centerRow - 1, centerCol - 5, "===========");
    putText(canvas, centerRow, centerCol - 5, "   TABLE   ");
    putText(canvas, centerRow + 1, centerCol - 5, "===========");

    // Imprimir canvas
    for (const auto& line : canvas) {
        cout << line << "\n";
    }

    cout << "\n------------------------------------------------------------\n";
    cout << "DETAILS\n";
    cout << "------------------------------------------------------------\n";

    for (int i = 0; i < n; i++) {
        cout << "Philosopher " << i
            << " | State: " << shortState(states[i]);

        if (shortState(states[i]).size() < 6) cout << " ";

        cout << " | Times eaten: " << eatCounts[i] << "\n";
    }

    cout << "\nForks:\n";
    for (int i = 0; i < n; i++) {
        cout << "Fork " << i << " -> " << forkState(forkOwners[i]) << "\n";
    }

    cout << "\nLegend:\n";
    cout << "T = THINKING\n";
    cout << "H = HUNGRY\n";
    cout << "E = EATING\n";
    cout << "F[i][ ] = fork free\n";
    cout << "F[i][X] = fork in use\n";

    cout << "\n============================================================\n";
    cout << "Presiona Enter para continuar...";
    cin.get();
}

void PhilosopherTask(DiningTable& table, int id) {
    random_device rd;
    mt19937 rng(rd() + id);

    while (running.load()) {
        int thinkTime = randomBetween(2500, 5000, rng);
        this_thread::sleep_for(chrono::milliseconds(thinkTime));

        if (!running.load()) {
            break;
        }

        table.takeForks(id);

        if (!running.load()) {
            table.putForks(id);
            break;
        }

        int eatTime = randomBetween(2000, 3500, rng);
        this_thread::sleep_for(chrono::milliseconds(eatTime));

        table.putForks(id);
    }

    lock_guard<mutex> lock(coutMutex);
    cout << "Philosopher " << id << " thread finished\n";
}

int main() {
    int numPhilosophers;
    cout << "Enter number of philosophers: ";
    cin >> numPhilosophers;

    if (numPhilosophers < 2) {
        cout << "The number of philosophers must be at least 2.\n";
        return 1;
    }

    DiningTable table(numPhilosophers);
    vector<thread> philosophers;

    for (int i = 0; i < numPhilosophers; ++i) {
        philosophers.emplace_back(PhilosopherTask, ref(table), i);
    }

    const int simulationSeconds = 30;
    const int refreshMs = 800;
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
