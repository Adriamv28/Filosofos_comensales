#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <mutex>

#include "DiningTable.h"

using namespace std;

//Mutex para proteger la salida de texto en consola
mutex coutMutex;

//Variable global para controlar cuando detener la simulacion
atomic<bool> running(true);

std::string stateToString(PhilosopherState state) {
    switch (state) {
    case PhilosopherState::THINKING:
        return "THINKING";
    case PhilosopherState::HUNGRY:
        return "HUNGRY ";
    case PhilosopherState::EATING:
        return "EATING ";
    default:
        return "UNKNOWN ";
    }
}

int randomBetween(int minMs, int maxMs, std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(minMs, maxMs);
    return dist(rng);
}


void printTableState(DiningTable& table, int n) {
    // Obtenemos copias seguras del estado compartido.
    std::vector<PhilosopherState> states = table.getAllStates();
    std::vector<int> forkOwners = table.getForkOwners();
    std::vector<int> eatCounts = table.getEatCounts();

    // Protegemos la impresión para que la consola no se mezcle
    // con otros posibles mensajes de otros hilos.
    std::lock_guard<std::mutex> lock(coutMutex);

    std::cout << "\n========================================\n";
    std::cout << "CURRENT TABLE STATE\n";
    std::cout << "========================================\n";

    // Mostrar estado de filósofos
    std::cout << "Philosophers:\n";
    for (int i = 0; i < n; i++) {
        std::cout << "  Philosopher " << i
            << " -> " << stateToString(states[i])
            << " | times eaten: " << eatCounts[i]
            << "\n";
    }

    // Mostrar estado de tenedores
    std::cout << "\nForks:\n";
    for (int i = 0; i < n; i++) {
        std::cout << "  Fork " << i << " -> ";
        if (forkOwners[i] == -1) {
            std::cout << "FREE";
        }
        else {
            std::cout << "USED BY PHILOSOPHER " << forkOwners[i];
        }
        std::cout << "\n";
    }

    std::cout << "========================================\n";
}

//FUNCION QUE EJECUTA UN FILOSOFO
//1. Piensa durante un tiempo aleatorio
//2. pide los tenedores con takeforks()
//3. come durante un tiempo aleatorio
//4. suelta los tenedores con putforks()
//5. repite mientras running sea true
void PhilosopherTask(DiningTable& table, int id) {
    random_device rd;
    mt19937 rng(rd() + id);

    while (running.load()) {
        //Fase 1, estar pensando
        int thinkTime = randomBetween(1000, 3000, rng);
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Philosopher" << id << " is THINKING for " << thinkTime << " ms\n";
        }
        this_thread::sleep_for(chrono::milliseconds(thinkTime));

        //Si la simulacion fue detenida, se sale del bucle para finalizar el hilo limpiamente
        if (!running.load()) {
            break;
        }

        //Fase 2, pedir los tenedores
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Philosopher " << id << " became HUNGRY and is trying to eat\n";
        }

        //Aqui el filosofo entra al monitor, si no puede comer se quedara esperando en TakeForks()
        table.takeForks(id);

        //Si algo se detuvo, se liberan recursos y se sale
        if (!running.load()) {
            table.putForks(id);
            break;
        }

        //Fase 3, Comer
        int eatTime = randomBetween(1000, 2000, rng);
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Philosopher " << id << " is EATING for " << eatTime << " ms\n";
        }
        this_thread::sleep_for(chrono::milliseconds(eatTime));

        //Fase 4, soltar los tenedores
        table.putForks(id);
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Philosopher " << id << " finished EATING and released the forks\n";
        }

        //Msj Final
        {
            lock_guard<mutex> lock(coutMutex);
            cout << "Philosopher " << id << " thread finished\n";
        }
    }
}


int main()
{
    //Cantidad de Filosofos
    int numPhilosophers = 5;

    //Creacion de la mesa
    DiningTable table(numPhilosophers);

    //Vector para guardar los hilos de los filosofos
    vector<thread> philosophers;

    /*
        Se crea un hilo por filosfo, y se ejecuta philosopherTask (table, i) para cada uno de ellos
    */

    for (int i = 0; i < numPhilosophers; ++i) {
        philosophers.emplace_back(PhilosopherTask, ref(table), i);
    }

    /*
        Hilo Principal, aqui se mostrara el estado de la mesa periodicamente
    */
    const int simulationSeconds = 20;

    for (int second = 0; second <= simulationSeconds; second++) {
        this_thread::sleep_for(chrono::seconds(1));

        {
            lock_guard<mutex> lock(coutMutex);
            cout << "\n [MAIN] Simulation second: " << second << endl;
        }

        printTableState(table, numPhilosophers);
    }

    //TERMINAR LA SIMULACION
    running.store(false);
    table.notifyAll();

    //Se espera a que todos los hilos terminen
    for (auto& t : philosophers) {
        if (t.joinable()) {
            t.join();
        }
    }

    //Estado Final
    cout << "\nSimulation finished. \n";
    printTableState(table, numPhilosophers);

    return 0;
}
