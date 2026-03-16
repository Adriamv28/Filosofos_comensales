#include "DiningTable.h"

// Constructor de la mesa
DiningTable::DiningTable(int numPhilosophers)
    : n(numPhilosophers),
      states(numPhilosophers, PhilosopherState::THINKING),
      forkOwner(numPhilosophers, -1),
      cvs(numPhilosophers),
      hungerTicket(numPhilosophers, -1),
      waiting(numPhilosophers, false),
      eatCount(numPhilosophers, 0),
      globalTicket(0)
{
}

// Devuelve el índice del vecino de la izquierda
int DiningTable::left(int i) {
    return (i + n - 1) % n;
}

// Devuelve el índice del vecino de la derecha
int DiningTable::right(int i) {
    return (i + 1) % n;
}

// Verifica si el filósofo i puede comer por disponibilidad básica
bool DiningTable::canEat(int i) {
    return states[i] == PhilosopherState::HUNGRY &&
           states[left(i)] != PhilosopherState::EATING &&
           states[right(i)] != PhilosopherState::EATING;
}

// Verifica si el filósofo i tiene prioridad sobre sus vecinos hambrientos
bool DiningTable::hasPriorityOverNeighbors(int i) {
    int l = left(i);
    int r = right(i);

    long long myTicket = hungerTicket[i];

    if (myTicket == -1) {
        return false;
    }

    if (states[l] == PhilosopherState::HUNGRY &&
        hungerTicket[l] != -1 &&
        hungerTicket[l] < myTicket) {
        return false;
    }

    if (states[r] == PhilosopherState::HUNGRY &&
        hungerTicket[r] != -1 &&
        hungerTicket[r] < myTicket) {
        return false;
    }

    return true;
}

/* FUNCION PARA TOMAR LOS TENEDORES */
void DiningTable::takeForks(int i) {
    unique_lock<mutex> lock(mtx);

    states[i] = PhilosopherState::HUNGRY;
    waiting[i] = true;
    hungerTicket[i] = globalTicket++;

    cvs[i].wait(lock, [&]() {
        return canEat(i) && hasPriorityOverNeighbors(i);
    });

    states[i] = PhilosopherState::EATING;
    waiting[i] = false;

    // El filósofo i toma su tenedor izquierdo y derecho
    forkOwner[i] = i;
    forkOwner[right(i)] = i;
}

/* FUNCION PARA SOLTAR LOS TENEDORES */
void DiningTable::putForks(int i) {
    unique_lock<mutex> lock(mtx);

    states[i] = PhilosopherState::THINKING;

    forkOwner[i] = -1;
    forkOwner[right(i)] = -1;

    waiting[i] = false;
    hungerTicket[i] = -1;

    eatCount[i]++;

    cvs[left(i)].notify_one();
    cvs[right(i)].notify_one();
    cvs[i].notify_one();
}

// Notifica a todos los hilos
void DiningTable::notifyAll() {
    lock_guard<mutex> lock(mtx);

    for (auto& cv : cvs) {
        cv.notify_one();
    }
}

// Devuelve copia de los estados de los filósofos
vector<PhilosopherState> DiningTable::getAllStates() {
    lock_guard<mutex> lock(mtx);
    return states;
}

// Devuelve copia de los estados de los tenedores
vector<int> DiningTable::getForkOwners() {
    lock_guard<mutex> lock(mtx);
    return forkOwner;
}

// Devuelve cuántas veces ha comido cada filósofo
vector<int> DiningTable::getEatCounts() {
    lock_guard<mutex> lock(mtx);
    return eatCount;
}
