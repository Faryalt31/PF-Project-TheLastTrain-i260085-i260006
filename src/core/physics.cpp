#include "physics.h"
#include "util.h"
#include "level.h"

// Movement validation and resource adjustments without structures


// Lift 2 stops are Room 4 on Floors 2, 4, and 5.
static bool isLift2Stop(int floor, int room) {
    return room == 4 && (floor == 2 || floor == 4 || floor == 5);
}

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    if (!isValidRoom(fromF, fromR) || !isValidRoom(toF, toR)) return false;
    if (fromF == toF && fromR == toR) return false;

    // Same floor: only neighbouring rooms (R1-R2, R2-R3, R3-R4) can connect.
    if (fromF == toF) {
        int diff = toR - fromR;
        if (diff != 1 && diff != -1) return false;

        int leftRoom = (fromR < toR) ? fromR : toR;
        char conn = horizontalConn[fromF - 1][leftRoom - 1];
        if (conn == CONN_NONE || conn == CONN_SOLID_WALL) return false;

        outConnType = conn;
        return true;
    }

    // Different floors: only staircases and lifts link floors.
    char vertical = getVerticalConnType(fromF, fromR, toF, toR);
    if (vertical == CONN_NONE) return false;

    outConnType = vertical;
    return true;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (!isValidRoom(targetFloor, targetRoom)) return false;

    switch (connType) {
        case CONN_DOOR:
        case CONN_WINDOW:
        case CONN_STAIRCASE:
        case CONN_LIFT_1:
            return true;

        case CONN_LOCKED_DOOR:
            return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);

        case CONN_LIFT_2:
            if (!isLift2Stop(targetFloor, targetRoom)) return false;
            // Normal service needs Fuse + Lift Pass; otherwise an emergency trip is required.
            return lift2Operational || emergencyTripsLeft > 0;

        default:
            // CONN_NONE and CONN_SOLID_WALL can never be traversed.
            return false;
    }
}

bool getMoveCost(char connType, int& deltaEnergy, int& deltaTime) {
    switch (connType) {
        case CONN_DOOR:
        case CONN_LOCKED_DOOR:
        case CONN_STAIRCASE:
            deltaEnergy = COST_MOVE_ORDINARY_ENERGY;
            deltaTime = COST_MOVE_ORDINARY_TIME;
            return true;

        case CONN_WINDOW:
            deltaEnergy = COST_MOVE_WINDOW_ENERGY;
            deltaTime = COST_MOVE_WINDOW_TIME;
            return true;

        case CONN_LIFT_1:
        case CONN_LIFT_2:
            deltaEnergy = COST_MOVE_LIFT_ENERGY;
            deltaTime = COST_MOVE_LIFT_TIME;
            return true;

        default:
            deltaEnergy = 0;
            deltaTime = 0;
            return false;
    }
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) return true;
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) return false;
    if (hasItem(inventory, inventoryCount, itemSymbol)) return false;   // items are unique

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;

    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            // Shift the remaining items left so the list stays contiguous.
            for (int j = i; j < inventoryCount - 1; j++) {
                inventory[j] = inventory[j + 1];
            }
            inventoryCount--;
            return true;
        }
    }
    return false;
}