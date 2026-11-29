#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

// Asks the player for a starting room until validateStartingRoom accepts one.
// Returns false if input ends (for example Ctrl+D), so the program can exit cleanly.
static bool selectStartRoom(int& playerFloor, int& playerRoom,
                            const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    string line;
    while (true) {
        cout << "Choose your starting room as floor and room, for example '1 1' (floor 1-"
             << NUM_FLOORS << ", room 1-" << ROOMS_PER_FLOOR << "): ";
        if (!getline(cin, line)) return false;

        istringstream input(line);
        int floor = 0;
        int room = 0;
        if (!(input >> floor >> room)) {
            cout << "Please enter two numbers.\n";
            continue;
        }
        if (!isValidRoom(floor, room) || !validateStartingRoom(floor, room, horizontalConn)) {
            cout << "That room is not a valid starting room. Try again.\n";
            continue;
        }
        playerFloor = floor;
        playerRoom = room;
        return true;
    }
}

int main() {
    // Player state
    int playerFloor = 0;          // 0 = not set yet; the state file may fix it
    int playerRoom = 0;
    int energy = INITIAL_ENERGY;
    int timeRemaining = INITIAL_TIME;
    int score = INITIAL_SCORE;

    char inventory[MAX_INVENTORY_CAPACITY] = {};
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objectives (all false until the state file says otherwise)
    bool objectives[NUM_OBJECTIVES] = {};

    // Building matrices
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {};
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM] = {};
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {};

    const char* mapFile = "./data/building.txt";
    const char* initStateFile = "./data/initial-state.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        cerr << "Error: could not load the building map from " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, timeRemaining,
                          score, inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "Error: could not load the initial state from " << initStateFile << "\n";
        return 1;
    }

    // START_ROOM is PLAYER_SELECTS in the state file, so ask the player unless it was fixed.
    if (playerFloor == 0 || playerRoom == 0) {
        if (!selectStartRoom(playerFloor, playerRoom, horizontalConn)) {
            cerr << "No starting room chosen. Exiting.\n";
            return 1;
        }
    }

    cout << "===========================================\n";
    cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cout << "===========================================\n";

    runSimulation(playerFloor, playerRoom, energy, timeRemaining, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}