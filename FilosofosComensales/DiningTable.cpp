#include "DiningTable.h"

//Constructor de la mesa
//Se inicializa todas las estructuras compartidas
DiningTable::DiningTable(int numPhilosophers)
    : n(numPhilosophers),
    states(numPhilosophers, PhilosopherState::THINKING), // todos empiezan pensando
    forkOwner(numPhilosophers, -1),                      // todos los tenedores empiezan libres
    cvs(numPhilosophers),                                // una condition_variable por filósofo
    hungerTicket(numPhilosophers, -1),                  // -1 significa que no tiene ticket activo
    waiting(numPhilosophers, false),                    // inicialmente nadie está esperando
    eatCount(numPhilosophers, 0),                       // nadie ha comido aún
    globalTicket(0)                                     // contador global arranca en 0
{
}

//Devuelve el índice del vecino de la izquierda
const int DiningTable::left(int i) {
    return (i + n - 1) % n;
}

//Devuelve el indice del vecino de la derecha
const int DiningTable::right(int i) {
    return (i + 1) % n;
}

//Verifica si el filosofo i puede comer por disponibilidad basica
//Verifica
//1.que realmente este hambriento
//2.que su vecino izq no este comiendo
//3.que su vecino der no este comiendo
const bool DiningTable::canEat(int i) {
    return states[i] == PhilosopherState::HUNGRY &&
        states[left(i)] != PhilosopherState::EATING &&
        states[right(i)] != PhilosopherState::EATING;
}


//Verifica si el filosofo i tiene prioridad sobre sus vecinos hambrientos
/*
    Se verifica lo siguiente:
    - Si alguno de los vecinos esta hambriento
    - Se utilizan los tickets, si el vecino tiene un ticket menor al del filosofo i
    significa que llego antes y por lo tanto tiene prioridad.

    Esto para reducir el starvation favoreciendo al filosofo que lleve mas tiempo esperando
*/
const bool DiningTable::hasPriorityOverNeighbors(int i) {
    int l = left(i);    //Vecino izq
    int r = right(i);   //Vecino der

    //Cargar ticket actual
    long long myTicket = hungerTicket[i];

    //Verificar que el ticket no sea invalido
    if (myTicket == -1) {
        return false;
    }

    //Revision vecino izq
    if (states[l] == PhilosopherState::HUNGRY &&
        hungerTicket[l] != -1 &&
        hungerTicket[l] < myTicket) {
        return false;
    }

    //Revision vecino der
    if (states[r] == PhilosopherState::HUNGRY &&
        hungerTicket[r] != -1 &&
        hungerTicket[r] < myTicket) {
        return false;
    }

    //Si no se cumple ninguna condicion, entonces si tiene prioridad
    return true;
}

/* FUNCION PARA TOMAR LOS TENEDORES
    Proceso para que un filosofo pueda comer:

    1. El filosofo entra en estado HUNGRY
    2. Recibe un ticket para establecer prioridad
    3. Espera hasta que:
        -Sus vecinos no esten comiendo
        -Tenga prioridad sobre sus vecinos hambrientos
    4. Cuando todo se cumple, pasa a estado EATING y se le asignan los dos tenedores

    Evitando asi un posible DEADLOCK
*/
void DiningTable::takeForks(int i) {
    //se utiliza unique_lock ya que condition_variable necesita este lock
    unique_lock<mutex> lock(mtx);

    //El filosofo anuncia que tiene hambre
    states[i] = PhilosopherState::HUNGRY;

    //Se marca su espera
    waiting[i] = true;

    //Se le asgina su ticket
    hungerTicket[i] = globalTicket++;

    // Espera hasta que la condición sea verdadera.
    // La lambda se reevalúa automáticamente cada vez que este hilo despierta.
    cvs[i].wait(lock, [&]() {
        return canEat(i) && hasPriorityOverNeighbors(i);
        });

    // Si salió del wait, significa que ya puede comer.
    states[i] = PhilosopherState::EATING;
    waiting[i] = false;

    //Asignacion de los tenedores
    //- el tenedor i seria el tenedor izq del filosfo i
    //- el tenedor right(i) seria su tenedor der
    forkOwner[i] = i;
    forkOwner[right(i)] = 1;
}


/* FUNCION PARA SOLTAR LOS TENEDORES
    Proceso:
    1. Cambiar el estado a THINKING
    2. Liberar los tenedores
    3. Limpiar el ticket
    4. aumentar contador de comidas
    5. notificar a los filosofos vecinos del cambio para que reintenten comer
*/
void DiningTable::putForks(int i) {
    unique_lock<mutex> lock(mtx);

    //Filosofo cambia a estado de pensar
    states[i] = PhilosopherState::THINKING;

    //Liberar tenedores asignados
    forkOwner[i] = -1;
    forkOwner[right(i)] = -1;

    //Quitar su estado de espera y su ticket
    waiting[i] = false;
    hungerTicket[i] = -1;

    //Se aumenta la cantidad de veces que ha comido
    eatCount[i]++;

    //Se notifica a los vecinos
    cvs[left(i)].notify_one();
    cvs[right(i)].notify_one();

    //Se notifica al mismo filosofo por si acaso
    cvs[i].notify_one();
}

//Se notifica a todos los hilos
void DiningTable::notifyAll() {
    lock_guard<mutex> lock(mtx);

    for (auto& cv : cvs) {
        cv.notify_one();
    }
}

//Se devuelve una copia de los estados de los filosofos
const vector<PhilosopherState> DiningTable::getAllStates() {
    lock_guard<mutex> lock(mtx);
    return states;
}

//Se devuelve una copia de los estados de los tenedores
const vector<int> DiningTable::getForkOwners() {
    lock_guard<mutex> lock(mtx);
    return forkOwner;
}

//Se devuleve cuantas veces a comido cada filosofo
const vector<int> DiningTable::getEatCounts() {
    lock_guard<mutex> lock(mtx);
    return eatCount;
}
