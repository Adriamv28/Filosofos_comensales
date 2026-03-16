#pragma once
#include <iostream>
#include <vector>
#include <mutex>
#include <condition_variable>

using namespace std;

//Clase para guardar el estado del filosofo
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
	vector<int> forkOwner; //-1 si nadie lo esta usando, o ID del filosofo que lo usa
	vector<condition_variable> cvs;
	vector<long long> hungerTicket;
	vector<bool> waiting;
	vector<int> eatCount;
	long long globalTicket;
	mutable mutex mtx;

public:
	DiningTable(int numPhilosophers);

	const int left(int i);
	const int right(int i);
	
	const bool canEat(int i);
	const bool hasPriorityOverNeighbors(int i);

	void takeForks(int i);
	void putForks(int i);
	void notifyAll();

	const vector<PhilosopherState> getAllStates();
	const vector<int> getForkOwners();
	const vector<int> getEatCounts();
};

