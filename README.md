# The Last Train - Programming Fundamentals Project

CS-1002: Programming Fundamentals (AI & DS)
Team: 26i-2628 · 26i-2539

A deterministic, text-based rescue game in C++17. The player explores a 5-floor, 20-room building to rescue an injured passenger and a stranded cat, find the clue digits that open the security cabinet (code 427) for the Train Key, repair Lift 2, and board the train on F5-R2 before Energy or Time runs out.

## Project Structure

include/     config.h, state.h, level.h, simulator.h, physics.h, switches.h, logger.h, util.h, viewer_iface.h
src/core/    main_core.cpp, level.cpp, simulator.cpp, physics.cpp, switches.cpp, logger.cpp, util.cpp, viewer_iface_core.cpp
data/        building.txt, initial-state.txt, test_*.txt (input test files)
out/         savegame.txt, game_summary.txt, sample_run_console.txt (sample run)
docs/        Project_Diagram.jpg, Flowchart.png, ConsoleUI.png


The code is procedural: game state is stored in primitive variables and parallel arrays
(horizontalConn[5][3], roomEntities[5][4][5], entityCounts[5][4], inventory[10], objectives[16]).

## Build
From the project root:
bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train

Or with CMake:
bash
cmake -S . -B build
cmake --build build


## Run
Always run from the project root so the relative paths ./data/ and ./out/ resolve:
bash
./last_train


1. Enter a starting floor (1-5) and room (1-4), e.g. 1 2. An invalid room starts you at F1-R1.
2. Each turn the game shows the building map ([X] is you), your energy, time, score, inventory, objectives and the items in the current room.
3. Choose an action:

| Key | Action | Input after it |
|---|---|---|
| 1 | Move | target floor and room, e.g. 3 2 |
| 2 | Inspect room (finds clue digits) | none |
| 3 | Collect item | item symbol, e.g. < |
| 4 | Use item | item symbol, e.g. * |
| 5 | Unlock cabinet (F5-R1) | code, e.g. 427 |
| 6 | Save game to out/savegame.txt | none |
| 7 | Load game from out/savegame.txt | none |
| 8 | Quit | none |

4. When the game ends (victory, out of energy/time, or quit), out/game_summary.txt is written.

*Win condition:* Train Key collected, passenger rescued, cat secured and fuse installed, then move into F5-R2.
*Lose condition:* Energy or Time reaches 0, or the player quits.

## Test Input Files
Each file in data/ is a complete list of commands that can be piped into the game:

| File | What it checks |
|---|---|
| test_full_mission.txt | Full mission route: key, clues, fuse, lift, cabinet, passenger, save |
| test_invalid_inputs.txt | Invalid start room, bad menu choices, blocked moves, missing items, wrong cabinet room |
| test_save_load.txt | Save, move away, load restores the saved position |
| test_emergency_card.txt | Emergency Access Card gives 3 Lift 2 trips, 4th trip is refused |
| test_out_of_time.txt | Repeated inspections until Time reaches 0 (defeat) |

Run one (Linux/macOS/Git Bash):
bash
./last_train < data/test_full_mission.txt

Windows PowerShell:
powershell
Get-Content data/test_full_mission.txt | ./last_train.exe


## Verifying Determinism
The game has no randomness, so identical inputs must give identical outputs.
bash
./last_train < data/test_full_mission.txt > run1.txt
cp out/game_summary.txt summary1.txt
./last_train < data/test_full_mission.txt > run2.txt
cp out/game_summary.txt summary2.txt
diff run1.txt run2.txt && diff summary1.txt summary2.txt && echo "Deterministic"

Both diff commands print nothing and Deterministic is shown. The committed out/ files are the
result of data/test_full_mission.txt.

## Output Files
- out/savegame.txt - floor, room, energy, time, score, inventory, 16 objective flags, emergency trips, room contents.
- out/game_summary.txt - final score, remaining energy and time, objective checklist, victory/defeat.