#pragma once
#include <iostream>
#include <vector>
#include <mutex>
#include <condition_variable>

using namespace std;

// Clase para guardar el estado del filósofo
enum class PhilosopherState {
    THINKING,
    HUNGRY,
    EATING
};

class DiningTable
{
private:
    int n;

    vector<PhilosopherState> states;
    vector<int> forkOwner; // -1 si nadie lo está usando, o ID del filósofo que lo usa
    vector<condition_variable> cvs;
    vector<long long> hungerTicket;
    vector<bool> waiting;
    vector<int> eatCount;
    long long globalTicket;
    mutable mutex mtx;

public:
    DiningTable(int numPhilosophers);

    int left(int i);
    int right(int i);

    bool canEat(int i);
    bool hasPriorityOverNeighbors(int i);

    void takeForks(int i);
    void putForks(int i);
    void notifyAll();

    vector<PhilosopherState> getAllStates() const;
    vector<int> getForkOwners() const;
    vector<int> getEatCounts() const;
    int getN() const { return n; }
};

