#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"

#include <iostream>
#include <sstream>
#include <string>
#include <limits>

namespace {

int roomEntityCount(const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
                    int floor, int room)
{
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        return 0;
    }
    return entityCounts[floor - 1][room - 1];
}

bool roomHasEntity(
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int floor, int room, char symbol)
{
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        return false;
    }

    int count = 0;
    while (count < MAX_ENTITIES_PER_ROOM &&
           roomEntities[floor - 1][room - 1][count] != ENT_NONE) {
        if (roomEntities[floor - 1][room - 1][count] == symbol) {
            return true;
        }
        ++count;
    }
    return false;
}

void removeRoomEntity(
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int floor, int room, int& entityCount, char symbol)
{
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        return;
    }

    char* entities = roomEntities[floor - 1][room - 1];
    for (int i = 0; i < entityCount; ++i) {
        if (entities[i] == symbol) {
            for (int j = i; j < entityCount - 1; ++j) {
                entities[j] = entities[j + 1];
            }
            --entityCount;
            entities[entityCount] = ENT_NONE;
            return;
        }
    }
}

const char* itemName(char symbol)
{
    switch (symbol) {
        case ENT_MASTER_KEY: return "Master Key";
        case ENT_ENERGY_PACK: return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
        case ENT_CLUE_4: return "Clue 4";
        case ENT_FUSE: return "Fuse";
        case ENT_LIFT_PASS: return "Lift Pass";
        case ENT_MEDICAL_KIT: return "Medical Kit";
        case ENT_EMERGENCY_CARD: return "Emergency Access Card";
        case ENT_CLUE_2: return "Clue 2";
        case ENT_CLUE_7: return "Clue 7";
        case ENT_CABINET_TRAIN_KEY: return "Train Key";
        case ENT_CAT_CARRIER: return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token";
        default: return "Unknown item";
    }
}

char parseItemName(const std::string& name)
{
    if (name == "key" || name == "masterkey" || name == "master_key") return ENT_MASTER_KEY;
    if (name == "energy" || name == "energypack" || name == "energy_pack") return ENT_ENERGY_PACK;
    if (name == "toolkit" || name == "emergencytoolkit") return ENT_EMERGENCY_TOOLKIT;
    if (name == "4" || name == "clue4" || name == "clue_4") return ENT_CLUE_4;
    if (name == "fuse") return ENT_FUSE;
    if (name == "liftpass" || name == "lift_pass") return ENT_LIFT_PASS;
    if (name == "medicalkit" || name == "medical_kit" || name == "medkit") return ENT_MEDICAL_KIT;
    if (name == "card" || name == "emergencycard" || name == "emergency_card") return ENT_EMERGENCY_CARD;
    if (name == "2" || name == "clue2" || name == "clue_2") return ENT_CLUE_2;
    if (name == "7" || name == "clue7" || name == "clue_7") return ENT_CLUE_7;
    if (name == "trainkey" || name == "train_key") return ENT_CABINET_TRAIN_KEY;
    if (name == "carrier" || name == "catcarrier" || name == "cat_carrier") return ENT_CAT_CARRIER;
    if (name == "token" || name == "observationtoken" || name == "observation_token") return ENT_OBSERVATION_TOKEN;
    return ENT_NONE;
}

bool allMissionObjectivesDone(const bool objectives[NUM_OBJECTIVES])
{
    return objectives[OBJ_PASSENGER_RESCUED] &&
           objectives[OBJ_CAT_SECURED] &&
           objectives[OBJ_FUSE_INSTALLED] &&
           objectives[OBJ_LIFT_PASS] &&
           objectives[OBJ_TRAIN_KEY];
}

void showHelp()
{
    std::cout << "\nCommands:\n"
              << "  help                 Show commands\n"
              << "  status               Show Energy, Time, Score and inventory\n"
              << "  map                  Show the building map\n"
              << "  inspect              Inspect the current room (reveals clues)\n"
              << "  collect <item>       Collect an item in this room\n"
              << "  use <item>           Use an item in the correct room\n"
              << "  code <digits>        Try the security cabinet code\n"
              << "  move <floor> <room>  Move to a connected room\n"
              << "  objectives           Show completed objectives\n"
              << "  save                 Save the current game\n"
              << "  load                 Load the saved game\n"
              << "  quit                 Exit the game\n\n"
              << "Item names: key, energy, toolkit, fuse, liftpass, medkit,\n"
              << "            card, carrier, trainkey, token, clue4, clue2, clue7\n\n";
}

} // namespace

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    std::string line;
    bool running = true;

    std::cout << "\nWelcome to THE LAST TRAIN! Type 'help' to see commands.\n";
    showHelp();

    while (running && !objectives[OBJ_MISSION_WON] && !objectives[OBJ_MISSION_FAILED]) {
        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);
        std::cout << "\nlast-train> ";
        if (!std::getline(std::cin, line)) {
            break;
        }

        std::istringstream input(line);
        std::string command;
        input >> command;
        if (command.empty()) continue;

        if (command == "help") {
            showHelp();
        } else if (command == "status") {
            renderDashboard(playerFloor, playerRoom, energy, time, score,
                            inventory, inventoryCount, emergencyTripsLeft);
        } else if (command == "map") {
            renderAsciiBuilding(playerFloor, playerRoom);
        } else if (command == "objectives") {
            renderObjectivesChecklist(objectives);
        } else if (command == "inspect") {
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities, roomEntityCount(entityCounts, playerFloor, playerRoom),
                                 objectives, score);
            renderRoomDetails(playerFloor, playerRoom, roomEntities,
                              roomEntityCount(entityCounts, playerFloor, playerRoom));
        } else if (command == "collect") {
            std::string requested;
            input >> requested;
            char symbol = parseItemName(requested);
            if (symbol == ENT_NONE) {
                std::cout << "Unknown item name. Type 'help' for item names.\n";
            } else {
                int& count = entityCounts[playerFloor - 1][playerRoom - 1];
                bool collected = handleCollectCommand(symbol, playerFloor, playerRoom,
                    energy, time, score, roomEntities, count,
                    inventory, inventoryCount, objectives);
                if (collected && symbol == ENT_EMERGENCY_CARD) {
                    emergencyTripsLeft = 3;
                    std::cout << "Emergency Lift 2 trips available: 3\n";
                }
            }
        } else if (command == "use") {
            std::string requested;
            input >> requested;
            char symbol = parseItemName(requested);
            if (symbol == ENT_NONE) {
                std::cout << "Unknown item name. Type 'help' for item names.\n";
            } else {
                handleUseCommand(symbol, playerFloor, playerRoom, energy, time,
                                 score, inventory, inventoryCount, objectives);
            }
        } else if (command == "code") {
            std::string code;
            input >> code;
            int& count = entityCounts[playerFloor - 1][playerRoom - 1];
            if (handleUnlockCabinetCommand(code.c_str(), playerFloor, playerRoom,
                                           objectives, score, roomEntities, count)) {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        } else if (command == "move") {
            int targetFloor = 0;
            int targetRoom = 0;
            if (!(input >> targetFloor >> targetRoom)) {
                std::cout << "Usage: move <floor> <room>\n";
            } else {
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn, inventory,
                                  inventoryCount, emergencyTripsLeft,
                                  objectives[OBJ_LIFT2_ACTIVE]);
            }
        } else if (command == "save") {
            if (saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom,
                    energy, time, score, inventory, inventoryCount, objectives,
                    emergencyTripsLeft, roomEntities, entityCounts)) {
                std::cout << "Game saved to out/savegame.txt\n";
            } else {
                std::cout << "Could not save game. Check that the out folder exists.\n";
            }
        } else if (command == "load") {
            if (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom,
                    energy, time, score, inventory, inventoryCount, objectives,
                    emergencyTripsLeft, roomEntities, entityCounts)) {
                std::cout << "Saved game loaded.\n";
            } else {
                std::cout << "No readable saved game was found.\n";
            }
        } else if (command == "quit") {
            running = false;
        } else {
            std::cout << "Unknown command. Type 'help'.\n";
        }

        if (energy <= 0 || time <= 0) {
            objectives[OBJ_MISSION_FAILED] = true;
            std::cout << "\nMISSION FAILED: Energy or Time reached zero.\n";
        }

        if (objectives[OBJ_MISSION_WON]) {
            std::cout << "\nMISSION COMPLETE! Final score: " << score << " / 520\n";
        }
    }

    bool victory = objectives[OBJ_MISSION_WON];
    if (victory || objectives[OBJ_MISSION_FAILED]) {
        writeGameSummaryReport("out/game_summary.txt", score, energy, time,
                               objectives, victory);
        std::cout << "Session summary written to out/game_summary.txt\n";
    }
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    char connection = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connection)) {
        std::cout << "Those rooms are not directly connected.\n";
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connection, inventory,
                     inventoryCount, emergencyTripsLeft, lift2Operational)) {
        std::cout << "You cannot use that connection yet. Check the required key or lift access.\n";
        return false;
    }

    int deltaEnergy = COST_MOVE_ORDINARY_ENERGY;
    int deltaTime = COST_MOVE_ORDINARY_TIME;
    if (connection == CONN_WINDOW) {
        deltaEnergy = COST_MOVE_WINDOW_ENERGY;
        deltaTime = COST_MOVE_WINDOW_TIME;
    } else if (connection == '1' || connection == '2' || connection == 'S') {
        deltaEnergy = COST_MOVE_LIFT_ENERGY;
        deltaTime = COST_MOVE_LIFT_TIME;
    }

    applyResourceDelta(energy, time, deltaEnergy, deltaTime);
    if (connection == '2' && !lift2Operational && emergencyTripsLeft > 0) {
        --emergencyTripsLeft;
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    std::cout << "Moved successfully to F" << currentFloor << "-R" << currentRoom << ".\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    std::cout << "Inspecting F" << currentFloor << "-R" << currentRoom << "...\n";

    const char* clueText = nullptr;
    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; ++i) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];
        int objectiveIndex = -1;
        if (symbol == ENT_CLUE_4) objectiveIndex = OBJ_CLUE_4;
        if (symbol == ENT_CLUE_2) objectiveIndex = OBJ_CLUE_2;
        if (symbol == ENT_CLUE_7) objectiveIndex = OBJ_CLUE_7;
        if (objectiveIndex >= 0 && !objectives[objectiveIndex]) {
            objectives[objectiveIndex] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            if (symbol == ENT_CLUE_4) clueText = "4";
            if (symbol == ENT_CLUE_2) clueText = "2";
            if (symbol == ENT_CLUE_7) clueText = "7";
            std::cout << "Clue discovered: " << clueText << " (+10 points)\n";
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) return false;

    if (!roomHasEntity(roomEntities, currentFloor, currentRoom, itemSymbol)) {
        std::cout << "That item is not in this room. Inspect the room first.\n";
        return false;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        std::cout << "The cabinet is locked. Find all clues and enter code 427 first.\n";
        return false;
    }
    if (itemSymbol == ENT_CAT || itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_PASSENGER) {
        std::cout << "This is an objective or terminal, not a collectible item. Use the required equipment.\n";
        return false;
    }
    // These three objects are consumed immediately and do not occupy inventory.
    bool instantBonus = itemSymbol == ENT_ENERGY_PACK ||
                        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                        itemSymbol == ENT_OBSERVATION_TOKEN;

    if (!instantBonus && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        std::cout << "Inventory is full.\n";
        return false;
    }
    if (!instantBonus && !addItem(inventory, inventoryCount, itemSymbol)) {
        std::cout << "Could not add item to inventory.\n";
        return false;
    }

    removeRoomEntity(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    } else if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    }

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    } else if (itemSymbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    } else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    } else if (itemSymbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    } else if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_TRAIN_KEY]) {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
    }

    std::cout << "Collected " << itemName(itemSymbol) << ".\n";
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        std::cout << "You do not have that item.\n";
        return false;
    }

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {
            std::cout << "Take the Fuse to the Control Panel in F3-R4.\n";
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            std::cout << "Fuse could not be installed.\n";
            return false;
        }
    } else if (itemSymbol == ENT_MEDICAL_KIT) {
        if (currentFloor != 4 || currentRoom != 1) {
            std::cout << "Use the Medical Kit in F4-R1 to rescue the passenger.\n";
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED]) return false;
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        std::cout << "Passenger rescued! (+100 points)\n";
    } else if (itemSymbol == ENT_CAT_CARRIER) {
        if (currentFloor != 3 || currentRoom != 3) {
            std::cout << "Take the Cat Carrier to the Cat in F3-R3.\n";
            return false;
        }
        if (objectives[OBJ_CAT_SECURED]) return false;
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        std::cout << "Cat secured! (+100 points)\n";
    } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != 5 || currentRoom != 2) {
            std::cout << "Take the Train Key to the boarding platform in F5-R2.\n";
            return false;
        }
        if (!objectives[OBJ_TRAIN_PREPARED]) {
            if (!allMissionObjectivesDone(objectives)) {
                std::cout << "The train is not ready. Rescue the passenger and cat, repair Lift 2, collect the Lift Pass, and acquire the Train Key.\n";
                return false;
            }
            objectives[OBJ_TRAIN_PREPARED] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            std::cout << "Train prepared and boarded! (+100 points)\n";
            if (!objectives[OBJ_MISSION_WON]) {
                objectives[OBJ_MISSION_WON] = true;
                applyScoreDelta(score, SCORE_MISSION_VICTORY);
                std::cout << "Full mission victory! (+100 points)\n";
            }
        }
    } else {
        std::cout << "This item has no direct use command.\n";
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1) {
        std::cout << "The security cabinet is in F5-R1.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        std::cout << "The cabinet is already unlocked.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        std::cout << "Incorrect code or missing clues. You need clues 4, 2 and 7, then enter 427.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    std::cout << "Cabinet unlocked! (+30 points). You can now collect the Train Key using: collect trainkey\n";
    (void)roomEntities;
    (void)entityCount;
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    return energy <= 0 || time <= 0 ||
           objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED];
}
