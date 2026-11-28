#include "level.h"
#include "util.h"

// Modular implementation using primitive arrays for map parsing and verification


#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

const int MAP_MAX_LINES = 64;

static bool isBlankLine(const char* s) {
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] != ' ' && s[i] != '\t' && s[i] != '\n' && s[i] != '\r') return false;
    }
    return true;
}


static bool isKnownEntitySymbol(char c) {
    switch (c) {
        case ENT_MASTER_KEY: case ENT_ENERGY_PACK: case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4: case ENT_FUSE: case ENT_CAT: case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS: case ENT_PASSENGER: case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD: case ENT_CLUE_2: case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY: case ENT_CAT_CARRIER: case ENT_OBSERVATION_TOKEN:
            return true;
        default:
            return false;
    }
}

// Reads the map block: lines from the first non-blank line up to the next blank line.
// Returns the number of lines stored, or -1 if the file cannot be opened.
static int readMapBlock(const char* filename, char lines[MAP_MAX_LINES][MAX_LINE_LEN]) {
    FILE* fp = std::fopen(filename, "r");
    if (fp == nullptr) return -1;

    int count = 0;
    char buffer[MAX_LINE_LEN];
    while (std::fgets(buffer, MAX_LINE_LEN, fp) != nullptr) {
        if (isBlankLine(buffer)) {
            if (count > 0) break;      // blank line after the map ends the block
            continue;                  // leading blank lines are skipped
        }
        if (count >= MAP_MAX_LINES) {
            std::fprintf(stderr, "Warning: map longer than %d lines; the rest is ignored.\n",
                         MAP_MAX_LINES);
            break;
        }
        std::strncpy(lines[count], buffer, MAX_LINE_LEN - 1);
        lines[count][MAX_LINE_LEN - 1] = '\0';
        count++;
    }
    std::fclose(fp);
    return count;
}

// Finds every "F<f>-R<r>" label in the map. Records the name row and label column of each room.
// Returns false if a label is missing, duplicated, out of range, or the grid is misaligned.
static bool findRoomLabels(char lines[MAP_MAX_LINES][MAX_LINE_LEN], int lineCount,
                           int labelLine[NUM_FLOORS][ROOMS_PER_FLOOR],
                           int labelCol[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    bool found[NUM_FLOORS][ROOMS_PER_FLOOR];
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) found[f][r] = false;
    }

    for (int i = 0; i < lineCount; i++) {
        for (int j = 0; lines[i][j] != '\0'; j++) {
            // Pattern F<digit>-R<digit>. Each check only runs if the previous one passed,
            // so we never read past the string terminator.
            if (lines[i][j] == 'F' && std::isdigit((unsigned char)lines[i][j + 1]) &&
                lines[i][j + 2] == '-' && lines[i][j + 3] == 'R' &&
                std::isdigit((unsigned char)lines[i][j + 4])) {

                int floor = lines[i][j + 1] - '0';
                int room  = lines[i][j + 4] - '0';
                if (!isValidRoom(floor, room)) {
                    std::fprintf(stderr, "Error: map label F%d-R%d is out of range.\n", floor, room);
                    return false;
                }
                if (found[floor - 1][room - 1]) {
                    std::fprintf(stderr, "Error: map label F%d-R%d appears twice.\n", floor, room);
                    return false;
                }
                found[floor - 1][room - 1] = true;
                labelLine[floor - 1][room - 1] = i;
                labelCol[floor - 1][room - 1] = j;
            }
        }
    }

    // Every room must exist, rooms on one floor share a row, and rooms are 12 columns apart
    // (11-character cell + 1-character border).
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (!found[f][r]) {
                std::fprintf(stderr, "Error: map is missing room F%d-R%d.\n", f + 1, r + 1);
                return false;
            }
            if (labelLine[f][r] != labelLine[f][0]) {
                std::fprintf(stderr, "Error: rooms of F%d are not on one map row.\n", f + 1);
                return false;
            }
            if (r > 0 && labelCol[f][r] != labelCol[f][r - 1] + 12) {
                std::fprintf(stderr, "Error: F%d-R%d is not aligned with the room grid.\n",
                             f + 1, r + 1);
                return false;
            }
        }
    }
    return true;
}

// Reads item symbols from each room cell on the entity row.
static bool extractEntities(char lines[MAP_MAX_LINES][MAX_LINE_LEN], int lineCount,
                            const int labelLine[NUM_FLOORS][ROOMS_PER_FLOOR],
                            const int labelCol[NUM_FLOORS][ROOMS_PER_FLOOR],
                            char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int entityRow = labelLine[f][r] + 1;
            if (entityRow >= lineCount) return false;

            int start = labelCol[f][r] - 1;   // first column inside the cell
            int end   = labelCol[f][r] + 9;   // last column inside the cell

            int count = 0;
            for (int col = start; col <= end; col++) {
                char c = lines[entityRow][col];
                if (c == '\0') break;
                if (c == ' ') continue;
                if (!isKnownEntitySymbol(c)) {
                    std::fprintf(stderr, "Warning: unknown map symbol '%c' in F%d-R%d ignored.\n",
                                 c, f + 1, r + 1);
                    continue;
                }
                if (count >= MAX_ENTITIES_PER_ROOM) {
                    std::fprintf(stderr, "Error: too many items in F%d-R%d.\n", f + 1, r + 1);
                    return false;
                }
                roomEntities[f][r][count] = c;
                count++;
            }
            entityCounts[f][r] = count;
        }
    }
    return true;
}

// Reads the D/W/L/# connector between each pair of neighbouring rooms on each floor.
static void extractHorizontalConnections(char lines[MAP_MAX_LINES][MAX_LINE_LEN],
                                         const int labelLine[NUM_FLOORS][ROOMS_PER_FLOOR],
                                         const int labelCol[NUM_FLOORS][ROOMS_PER_FLOOR],
                                         char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {
            char c = lines[labelLine[f][r]][labelCol[f][r] + 10];
            switch (c) {
                case 'D': horizontalConn[f][r] = CONN_DOOR; break;
                case 'W': horizontalConn[f][r] = CONN_WINDOW; break;
                case 'L': horizontalConn[f][r] = CONN_LOCKED_DOOR; break;
                case '#': horizontalConn[f][r] = CONN_SOLID_WALL; break;
                default:  horizontalConn[f][r] = CONN_NONE; break;   // includes lift shaft '1'
            }
        }
    }
}

// ---------------- Public functions ----------------

bool isValidRoom(int floor, int room) {
    return floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr) return false;

    static char mapLines[MAP_MAX_LINES][MAX_LINE_LEN];
    int labelLine[NUM_FLOORS][ROOMS_PER_FLOOR];
    int labelCol[NUM_FLOORS][ROOMS_PER_FLOOR];

    int lineCount = readMapBlock(filename, mapLines);
    if (lineCount <= 0) {
        std::fprintf(stderr, "Error: could not read map from %s\n", filename);
        return false;
    }

    // Clear outputs so stale data never survives a failed load.
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++) roomEntities[f][r][k] = ENT_NONE;
        }
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) horizontalConn[f][r] = CONN_NONE;
    }

    if (!findRoomLabels(mapLines, lineCount, labelLine, labelCol)) return false;
    if (!extractEntities(mapLines, lineCount, labelLine, labelCol, roomEntities, entityCounts)) {
        return false;
    }
    extractHorizontalConnections(mapLines, labelLine, labelCol, horizontalConn);
    return true;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if (filename == nullptr) return false;
    FILE* fp = std::fopen(filename, "r");
    if (fp == nullptr) return false;

    // Defaults from config.h. All objectives start false, as the manual specifies.
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;     // the Emergency Access Card has not been collected yet
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = false;

    char line[MAX_LINE_LEN];
    while (std::fgets(line, MAX_LINE_LEN, fp) != nullptr) {
        char* colon = std::strchr(line, ':');
        if (colon == nullptr) continue;

        *colon = '\0';
        char* key = line;
        char* value = colon + 1;
        trimWhitespace(key);
        trimWhitespace(value);

        if (stringEquals(key, "INITIAL_ENERGY")) {
            energy = clampInt((int)std::strtol(value, nullptr, 10), 0, MAX_ENERGY);
        } else if (stringEquals(key, "INITIAL_TIME")) {
            time = clampInt((int)std::strtol(value, nullptr, 10), 0, MAX_TIME);
        } else if (stringEquals(key, "INITIAL_SCORE")) {
            score = (int)std::strtol(value, nullptr, 10);
        } else if (stringEquals(key, "START_ROOM")) {
            // "PLAYER_SELECTS" leaves the choice to the player. "F<f>-R<r>" fixes it.
            int f = 0, r = 0;
            if (std::sscanf(value, "F%d-R%d", &f, &r) == 2 && isValidRoom(f, r)) {
                playerFloor = f;
                playerRoom = r;
            }
        } else if (stringEquals(key, "INITIAL_INVENTORY")) {
            // "NONE" contains no item symbols, so only real symbols are added.
            for (int i = 0; value[i] != '\0'; i++) {
                if (isKnownEntitySymbol(value[i]) && inventoryCount < MAX_INVENTORY_CAPACITY) {
                    inventory[inventoryCount] = value[i];
                    inventoryCount++;
                }
            }
        }
        // MAX_ENERGY, MAX_TIME, and the objective lines are not read from the file:
        // config.h and the manual define them.
    }

    std::fclose(fp);
    return true;
}

char getVerticalConnType(int fromFloor, int fromRoom, int toFloor, int toRoom) {
    if (!isValidRoom(fromFloor, fromRoom) || !isValidRoom(toFloor, toRoom)) return CONN_NONE;
    if (fromFloor == toFloor) return CONN_NONE;

    int lo = (fromFloor < toFloor) ? fromFloor : toFloor;
    int hi = (fromFloor < toFloor) ? toFloor : fromFloor;

    // Staircases (Room 1 only): S1 = F1-F2, S2 = F2-F3, S3 = F4-F5.
    if (fromRoom == 1 && toRoom == 1 &&
        ((lo == 1 && hi == 2) || (lo == 2 && hi == 3) || (lo == 4 && hi == 5))) {
        return CONN_STAIRCASE;
    }

    // Lift 1: Rooms 2 and 3 on Floors 1 and 2.
    if (lo == 1 && hi == 2 &&
        (fromRoom == 2 || fromRoom == 3) && (toRoom == 2 || toRoom == 3)) {
        return CONN_LIFT_1;
    }

    // Lift 2: Room 4 on Floors 2, 4, and 5 (bypasses Floor 3).
    if (fromRoom == 4 && toRoom == 4 &&
        (fromFloor == 2 || fromFloor == 4 || fromFloor == 5) &&
        (toFloor == 2 || toFloor == 4 || toFloor == 5)) {
        return CONN_LIFT_2;
    }

    return CONN_NONE;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (!isValidRoom(startFloor, startRoom)) return false;

    int f = startFloor - 1;
    int r = startRoom - 1;

    // A usable horizontal passage to the left or right on the same floor.
    if (r > 0) {
        char c = horizontalConn[f][r - 1];
        if (c != CONN_NONE && c != CONN_SOLID_WALL) return true;
    }
    if (r < ROOMS_PER_FLOOR - 1) {
        char c = horizontalConn[f][r];
        if (c != CONN_NONE && c != CONN_SOLID_WALL) return true;
    }

    // Otherwise a staircase or lift from this room counts.
    for (int g = 1; g <= NUM_FLOORS; g++) {
        if (getVerticalConnType(startFloor, startRoom, g, startRoom) != CONN_NONE) return true;
    }
    return false;
}

const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:        return "Master Key";
        case ENT_ENERGY_PACK:       return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
        case ENT_CLUE_4:            return "Clue Digit 4";
        case ENT_FUSE:              return "Fuse";
        case ENT_CAT:               return "Stranded Cat";
        case ENT_CONTROL_PANEL:     return "Control Panel";
        case ENT_LIFT_PASS:         return "Lift Pass";
        case ENT_PASSENGER:         return "Injured Passenger";
        case ENT_MEDICAL_KIT:       return "Medical Kit";
        case ENT_EMERGENCY_CARD:    return "Emergency Access Card";
        case ENT_CLUE_2:            return "Clue Digit 2";
        case ENT_CLUE_7:            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:       return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token";
        default:                    return "Unknown";
    }
}
