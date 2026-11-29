# The Last Train - Programming Fundamentals Project

**CS-1002: Programming Fundamentals (AI & DS)**

## Architecture Overview

This project strictly follows primitive procedural programming concepts.

- **No Structs / No OOP:** All variables, game statuses, inventory, and building rooms are stored using primitive data types (`int`, `char`, `bool`) and multidimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`), configuration (`initial-state.txt`), and test input files.
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Project diagrams, flowchart, and console UI documentation.

## Build Instructions (g++ C++17)

Compile the project from the root directory using:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

## Running the Simulation

1. Open the project folder in Terminal.
2. Make sure the terminal is in the project root directory (the folder containing `include/`, `src/`, and `data/`).
3. Run the game:

   ```bash
   ./last_train
   ```

4. Enter the starting floor and room when prompted (for example, `5 1`).
5. Type `help` to display the available commands.
6. Use commands such as `status`, `map`, `inspect`, `move`, `collect`, `use`, and `objectives` to play the game.
7. Use `save` to save the current game state and `load` to resume a previously saved game.
8. The program writes the saved game state to `out/savegame.txt` and the final session report to `out/game_summary.txt` when the relevant operations are performed.

## Testing and Deterministic Output Verification

The simulation is designed to produce reproducible results when given the same initial state and the same sequence of player commands.

The project includes input test files in the `data/` directory:

- `test_win.txt` – Tests a successful mission completion.
- `test_loose.txt` – Tests a mission failure scenario.

### Steps to Verify Determinism

1. Make sure the program has been compiled successfully.
2. Run the successful test input and save its terminal output:

   ```bash
   ./last_train < data/test_win.txt > /tmp/run1.txt
   ```

3. Copy the generated session summary:

   ```bash
   cp out/game_summary.txt /tmp/summary1.txt
   ```

4. Run the exact same input again:

   ```bash
   ./last_train < data/test_win.txt > /tmp/run2.txt
   ```

5. Copy the second session summary:

   ```bash
   cp out/game_summary.txt /tmp/summary2.txt
   ```

6. Compare the terminal outputs:

   ```bash
   diff -u /tmp/run1.txt /tmp/run2.txt
   ```

7. Compare the generated session summaries:

   ```bash
   diff -u /tmp/summary1.txt /tmp/summary2.txt
   ```

If both comparison commands produce no differences, the repeated runs generated identical terminal outputs and session summaries.

The same procedure can be repeated with `data/test_loose.txt` to verify that the mission failure scenario also produces reproducible results.

### Expected Results

- The successful test should complete the mission and generate a victory summary.
- The failure test should reach the mission failure condition and generate a defeat summary.
- Repeated runs using identical inputs should produce identical results, including resource values, scores, and objective states.