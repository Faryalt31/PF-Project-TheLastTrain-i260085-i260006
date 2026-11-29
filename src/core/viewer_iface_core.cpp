#include "viewer_iface.h"
#include "util.h"
#include <iostream>

using namespace std;

// Terminal UI and dashboard rendering using primitive parameters


void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    printHeader("THE LAST TRAIN - STATUS");
    cout << "Location: F" << playerFloor << "-R" << playerRoom << '\n'
         << "Energy: " << energy << "/" << MAX_ENERGY << '\n'
         << "Time:   " << time << "/" << MAX_TIME << '\n'
         << "Score:  " << score << '\n'
         << "Emergency Lift 2 trips: " << emergencyTripsLeft << '\n'
         << "Inventory: ";
    if (inventoryCount == 0) cout << "(empty)";
    for (int i = 0; i < inventoryCount; ++i) {
        cout << inventory[i];
        if (i + 1 < inventoryCount) cout << ' ';
    }
    cout << "\n";
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) return;
    cout << "\nRoom F" << floor << "-R" << room << " contains: ";
    bool found = false;
    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; ++i) {
        char symbol = roomEntities[floor - 1][room - 1][i];
        if (symbol != ENT_NONE) { cout << symbol << ' '; found = true; }
    }
    if (!found) cout << "no visible items";
    cout << '\n';
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    printHeader("BUILDING MAP (P = YOU)");
    for (int f = NUM_FLOORS; f >= 1; --f) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; ++r) {
            cout << "[";
            if (f == playerFloor && r == playerRoom) cout << 'P';
            else cout << 'F' << f << 'R' << r;
            cout << "] ";
        }
        cout << '\n';
    }
    cout << "Connections: doors, windows, locked door, stairs, Lift 1 and Lift 2.\n";
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    const char* names[NUM_OBJECTIVES] = {
        "Master Key collected", "Clue 4 discovered", "Clue 2 discovered", "Clue 7 discovered",
        "Security cabinet unlocked", "Train Key acquired", "Fuse collected", "Fuse installed",
        "Lift Pass collected", "Lift 2 activated", "Passenger rescued", "Cat Carrier collected",
        "Cat secured", "Train prepared and boarded", "Mission victory", "Mission failed"
    };
    printHeader("OBJECTIVES");
    for (int i = 0; i < NUM_OBJECTIVES; ++i)
        cout << (objectives[i] ? "[X] " : "[ ] ") << names[i] << '\n';
}
