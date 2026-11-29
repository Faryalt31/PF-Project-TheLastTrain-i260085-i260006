// File persistence for savegame.txt and game_summary.txt using primitive variables
#include "logger.h"
#include "util.h"
#include <fstream>
#include <string>

using namespace std;

// writes the savegame file 
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (!filename || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;
    ofstream out(filename);
    if (!out) return false;
    out << "LAST_TRAIN_SAVE_V1\n" << playerFloor << ' ' << playerRoom << '\n'
        << energy << ' ' << time << ' ' << score << '\n'
        << inventoryCount << ' ' << emergencyTripsLeft << '\n';
    for (int i = 0; i < inventoryCount; ++i) out << inventory[i] << ' ';
    out << '\n';
    for (int i = 0; i < NUM_OBJECTIVES; ++i) out << (objectives[i] ? 1 : 0) << ' ';
    out << '\n';
    for (int f = 0; f < NUM_FLOORS; ++f) {
        for (int r = 0; r < ROOMS_PER_FLOOR; ++r) {
            int count = entityCounts[f][r];
            if (count < 0 || count > MAX_ENTITIES_PER_ROOM) return false;
            out << count << ' ';
            for (int e = 0; e < count; ++e) out << static_cast<int>(static_cast<unsigned char>(roomEntities[f][r][e])) << ' ';
            out << '\n';
        }
    }
    return static_cast<bool>(out);
}

// loads content back from the savegame file 
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (!filename) return false;
    ifstream in(filename);
    if (!in) return false;
    string magic;
    int pf, pr, en, tm, sc, ic, trips;
    if (!(in >> magic) || magic != "LAST_TRAIN_SAVE_V1" ||
        !(in >> pf >> pr >> en >> tm >> sc >> ic >> trips)) return false;
    if (pf < 1 || pf > NUM_FLOORS || pr < 1 || pr > ROOMS_PER_FLOOR ||
        en < 0 || en > MAX_ENERGY || tm < 0 || tm > MAX_TIME ||
        ic < 0 || ic > MAX_INVENTORY_CAPACITY || trips < 0 || trips > 3) return false;
    char tempInventory[MAX_INVENTORY_CAPACITY] = {};
    bool tempObjectives[NUM_OBJECTIVES] = {};
    char tempEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM] = {};
    int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {};
    for (int i = 0; i < ic; ++i) if (!(in >> tempInventory[i])) return false;
    for (int i = 0, value; i < NUM_OBJECTIVES; ++i) {
        if (!(in >> value) || (value != 0 && value != 1)) return false;
        tempObjectives[i] = value != 0;
    }
    for (int f = 0; f < NUM_FLOORS; ++f) for (int r = 0; r < ROOMS_PER_FLOOR; ++r) {
        int count;
        if (!(in >> count) || count < 0 || count > MAX_ENTITIES_PER_ROOM) return false;
        tempCounts[f][r] = count;
        for (int e = 0, value; e < count; ++e) {
            if (!(in >> value) || value < 0 || value > 255) return false;
            tempEntities[f][r][e] = static_cast<char>(value);
        }
    }
    playerFloor = pf; playerRoom = pr; energy = en; time = tm; score = sc;
    inventoryCount = ic; emergencyTripsLeft = trips;
    for (int i = 0; i < ic; ++i) inventory[i] = tempInventory[i];
    for (int i = 0; i < NUM_OBJECTIVES; ++i) objectives[i] = tempObjectives[i];
    for (int f = 0; f < NUM_FLOORS; ++f) for (int r = 0; r < ROOMS_PER_FLOOR; ++r) {
        entityCounts[f][r] = tempCounts[f][r];
        for (int e = 0; e < MAX_ENTITIES_PER_ROOM; ++e) roomEntities[f][r][e] = tempEntities[f][r][e];
    }
    return true;
}


// writes the game_summary.txt file 
void writeGameSummaryReport(const char* filename, int score, int remainingEnergy,
                            int remainingTime, const bool objectives[NUM_OBJECTIVES], bool victory)
{
    if (!filename) return;
    ofstream out(filename);
    if (!out) return;
    const char* names[NUM_OBJECTIVES] = {
        "Master Key", "Clue 4", "Clue 2", "Clue 7", "Cabinet unlocked", "Train Key",
        "Fuse collected", "Fuse installed", "Lift Pass", "Lift 2 active", "Passenger rescued",
        "Cat Carrier", "Cat secured", "Train prepared", "Mission won", "Mission failed"
    };
    out << "THE LAST TRAIN - FINAL SESSION SUMMARY\n"
        << "Result: " << (victory ? "VICTORY" :
        (objectives[OBJ_MISSION_FAILED] ? "DEFEAT" : "QUIT/ABANDONED")) << '\n'
        << "Score: " << score << "\nRemaining Energy: " << remainingEnergy
        << "\nRemaining Time: " << remainingTime << "\n\nObjectives:\n";
        
    for (int i = 0; i < NUM_OBJECTIVES; ++i)
        out << (objectives[i] ? "[X] " : "[ ] ") << names[i] << '\n';
}
