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
#include <filesystem>

//------------------------
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  include <shellapi.h>
#endif
//-------------------------

#include "DiningTable.h"
#include "httplib.h"

using namespace std;

//Variables globales de control
mutex coutMutex;
atomic<bool> running(true);
atomic<int>   elapsedSeconds(0);
const int     SIM_DURATION_SEC = 30;
const int     HTTP_PORT = 8080;

//Utilidades 

int randomBetween(int minMs, int maxMs, mt19937& rng) {
    uniform_int_distribution<int> dist(minMs, maxMs);
    return dist(rng);
}

string stateToString(PhilosopherState s) {
    switch (s) {
    case PhilosopherState::THINKING: return "THINKING";
    case PhilosopherState::HUNGRY:   return "HUNGRY";
    case PhilosopherState::EATING:   return "EATING";
    default:                         return "UNKNOWN";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// buildJSON
//   Serializa el estado completo de la mesa en JSON.
//   Formato:
//   {
//     "n": 5,
//     "elapsed": 12,
//     "duration": 30,
//     "running": true,
//     "philosophers": [
//       { "id": 0, "state": "EATING", "eatCount": 3 }, ...
//     ],
//     "forks": [
//       { "id": 0, "owner": 0 }, ...   // owner -1 = libre
//     ]
//   }
// ─────────────────────────────────────────────────────────────────────────────
string buildJSON(DiningTable& table) {
    const int n = table.getN();
    auto states = table.getAllStates();
    auto forkOwners = table.getForkOwners();
    auto eatCounts = table.getEatCounts();

    ostringstream j;
    j << "{"
        << "\"n\":" << n << ","
        << "\"elapsed\":" << elapsedSeconds.load() << ","
        << "\"duration\":" << SIM_DURATION_SEC << ","
        << "\"running\":" << (running.load() ? "true" : "false") << ","
        << "\"philosophers\":[";

    for (int i = 0; i < n; i++) {
        if (i) j << ",";
        j << "{"
            << "\"id\":" << i << ","
            << "\"state\":\"" << stateToString(states[i]) << "\","
            << "\"eatCount\":" << eatCounts[i]
            << "}";
    }
    j << "],\"forks\":[";
    for (int i = 0; i < n; i++) {
        if (i) j << ",";
        j << "{\"id\":" << i << ",\"owner\":" << forkOwners[i] << "}";
    }
    j << "]}";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// serverThread
//   Levanta un servidor HTTP minimalista en localhost:8080.
//   Endpoints:
//     GET /state  →  JSON del estado actual (CORS abierto para el frontend)
//     GET /stop   →  solicita fin de simulación
// ─────────────────────────────────────────────────────────────────────────────
void serverThread(DiningTable& table) {
    httplib::Server svr;

    // Cabeceras CORS para que el HTML local pueda hacer fetch()
    auto cors = [](httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, OPTIONS");
        res.set_header("Cache-Control", "no-cache");
        };

    svr.Get("/state", [&](const httplib::Request&, httplib::Response& res) {
        res.set_content(buildJSON(table), "application/json");
        cors(res);
        });

    svr.Get("/stop", [&](const httplib::Request&, httplib::Response& res) {
        running.store(false);
        table.notifyAll();
        res.set_content("{\"ok\":true}", "application/json");
        cors(res);
        svr.stop();
        });

    // OPTIONS preflight para CORS
    svr.Options(".*", [&](const httplib::Request&, httplib::Response& res) {
        cors(res);
        res.status = 204;
        });

    {
        lock_guard<mutex> lk(coutMutex);
        cout << "[Server] Escuchando en http://localhost:" << HTTP_PORT << "\n";
    }
    svr.listen("0.0.0.0", HTTP_PORT);
}

//Ejecuta un hilo por cada filosofo
void PhilosopherTask(DiningTable& table, int id) {
    random_device rd;
    mt19937 rng(rd() + id);

    while (running.load()) {
        //Pensar
        int thinkTime = randomBetween(2500, 5000, rng);
        this_thread::sleep_for(chrono::milliseconds(thinkTime));

        if (!running.load()) {
            break;
        }

        //Intentar tomar tenedores (Bloqueante)
        table.takeForks(id);

        if (!running.load()) {
            table.putForks(id);
            break;
        }

        //Comer
        int eatTime = randomBetween(2000, 3500, rng);
        this_thread::sleep_for(chrono::milliseconds(eatTime));

        //Soltar los tenedores
        table.putForks(id);
    }

    lock_guard<mutex> lock(coutMutex);
    cout << "Philosopher " << id << " thread finished\n";
}

int main() {
    // ── 1. Configuración ────────────────────────────────────────────────────
    int numPhilosophers;
    cout << "Ingresa el numero de filosofos (minimo 2): ";
    cin >> numPhilosophers;

    if (numPhilosophers < 2) {
        cerr << "El numero de filosofos debe ser al menos 2.\n";
        return 1;
    }

    DiningTable table(numPhilosophers);

    // ── 2. Hilo del servidor HTTP ────────────────────────────────────────────
    thread srv(serverThread, ref(table));
    srv.detach();

    // Pequeña pausa para que el servidor levante antes de abrir el browser
    this_thread::sleep_for(chrono::milliseconds(300));
    
    // ── 4. Lanzar hilos de filósofos ─────────────────────────────────────────
    vector<thread> philosophers;
    philosophers.reserve(numPhilosophers);
    for (int i = 0; i < numPhilosophers; i++)
        philosophers.emplace_back(PhilosopherTask, ref(table), i);

    // ── 5. Temporizador principal (tick cada 1s) ─────────────────────────────
    for (int s = 0; s < SIM_DURATION_SEC && running.load(); s++) {
        this_thread::sleep_for(chrono::seconds(1));
        elapsedSeconds.store(s + 1);

        lock_guard<mutex> lk(coutMutex);
        cout << "[Sim] " << (s + 1) << " / " << SIM_DURATION_SEC << " s\n";
    }

    // ── 6. Shutdown limpio ───────────────────────────────────────────────────
    running.store(false);
    table.notifyAll();

    for (auto& t : philosophers)
        if (t.joinable()) t.join();

    cout << "\n[Sim] Simulacion finalizada.\n";

    // Resumen final de comidas
    auto counts = table.getEatCounts();
    cout << "─────────────────────────\n";
    cout << "Resumen de comidas:\n";
    for (int i = 0; i < numPhilosophers; i++)
        cout << "  Filosofo " << i << ": " << counts[i] << " veces\n";

    return 0;
}
