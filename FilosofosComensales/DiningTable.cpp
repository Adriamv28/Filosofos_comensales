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

// Verifica si el filósofo i puede comer, esto solo si ninguno de sus vecinos contiguos esta comiendo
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

    //Verificar que el ticket no sea invalido por seguridad
    if (myTicket == -1) {
        return false;
    }

    //Si el vecino izquierdo tiene ticket menor, tiene prioridad
    if (states[l] == PhilosopherState::HUNGRY &&
        hungerTicket[l] != -1 &&
        hungerTicket[l] < myTicket) {
        return false;
    }
    //mismo caso
    if (states[r] == PhilosopherState::HUNGRY &&
        hungerTicket[r] != -1 &&
        hungerTicket[r] < myTicket) {
        return false;
    }

    return true;
}

/* FUNCION PARA TOMAR LOS TENEDORES
    Seccion Critica
    1. Adquiere el Lock
    2. Se coloca al filosofo como HUNGRY y se le asigna un ticket
    3. Se coloca en espera hasta que pueda comer de acuerdo a su prioridad
    4. Se marca como EATING y se registra la propiedad en los tenedores
*/
void DiningTable::takeForks(int i) {
    unique_lock<mutex> lock(mtx);

    states[i] = PhilosopherState::HUNGRY;
    waiting[i] = true;
    hungerTicket[i] = globalTicket++;

    //Espera activa Bloqueada: el cv se reactiva cada vez que un vecino suelta sus tenedores
    cvs[i].wait(lock, [&]() {
        return canEat(i) && hasPriorityOverNeighbors(i);
    });

    states[i] = PhilosopherState::EATING;
    waiting[i] = false;

    // El filósofo i toma su tenedor izquierdo y derecho
    forkOwner[i] = i;           //tenedor izquiedo
    forkOwner[right(i)] = i;    //tenedor derecho
}

/* FUNCION PARA SOLTAR LOS TENEDORES */
/*
    Seccion Critica
    1. Adquiere el lock
    2. Devuelve al filosofo al estado THINKING
    3. Libera a los tenedores
    4. Se notifica a los vecinos para que vuelvan a evaluar si pueden comer
*/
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

// Notifica a todos los hilos para apagarse limpiamente
void DiningTable::notifyAll() {
    lock_guard<mutex> lock(mtx);

    for (auto& cv : cvs) {
        cv.notify_one();
    }
}

// Devuelve copia de los estados de los filósofos
vector<PhilosopherState> DiningTable::getAllStates() const {
    lock_guard<mutex> lock(mtx);
    return states;
}

// Devuelve copia de los estados de los tenedores
vector<int> DiningTable::getForkOwners() const {
    lock_guard<mutex> lock(mtx);
    return forkOwner;
}


// Devuelve cuántas veces ha comido cada filósofo
vector<int> DiningTable::getEatCounts() const{
    lock_guard<mutex> lock(mtx);
    return eatCount;
}
