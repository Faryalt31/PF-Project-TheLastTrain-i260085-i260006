#include "switches.h"
#include "physics.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures


bool canUseLift1(int fromFloor, int toFloor)
{
    return (fromFloor == 1 && toFloor == 2) ||
           (fromFloor == 2 && toFloor == 1);
}

// Lift 2 connects floors 2, 4 and 5. Before repair, emergency trips
// are allowed. After repair, it can be used normally.
bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational, int emergencyTripsLeft)
{
    bool validFloorPair =
        (fromFloor == 2 && (toFloor == 4 || toFloor == 5)) ||
        (fromFloor == 4 && (toFloor == 2 || toFloor == 5)) ||
        (fromFloor == 5 && (toFloor == 2 || toFloor == 4));

    if (!validFloorPair) {
        return false;
    }

    return lift2Operational || emergencyTripsLeft > 0;
}



// The locked door between F3-R1 and F3-R2 needs the Master Key.
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],
                      int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}



// Install the Fuse at the Control Panel. The caller checks that the
// player is standing in F3-R4 before calling this function.
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],
                             int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES],
                             int& score)
{
    if (objectives[OBJ_FUSE_INSTALLED]) {
        return false;
    }

    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }

    if (!removeItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }

    objectives[OBJ_FUSE_COLLECTED] = true;
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}


// The three clues must have been discovered before code 427 is accepted.
bool verifyCabinetCode(const char* enteredCode,
                       const bool objectives[NUM_OBJECTIVES])
{
    if (enteredCode == nullptr) {
        return false;
    }

    return objectives[OBJ_CLUE_4] &&
           objectives[OBJ_CLUE_2] &&
           objectives[OBJ_CLUE_7] &&
           stringEquals(enteredCode, "427");
}
