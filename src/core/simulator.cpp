#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

bool handleMoveCommand(int targetFloor, int targetRoom, int &currentFloor, int &currentRoom, int &energy, int &time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY],
                       int inventoryCount, int &emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor > NUM_FLOORS || targetFloor < 1 || currentFloor > NUM_FLOORS || currentFloor < 1 || targetRoom > ROOMS_PER_FLOOR || targetRoom < 1 || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1 ||
        energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY || emergencyTripsLeft < 0 || emergencyTripsLeft > 3)
        return false;

    if (targetFloor == currentFloor && targetRoom == currentRoom)
        return false;

    char conntype;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, conntype))
        return false;

    if (!canTraverse(targetFloor, targetRoom, conntype, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
        return false;

    if (conntype == 'D' || conntype == 'L' || conntype == 'S')
    {

        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }

    else if (conntype == 'W')
    {

        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    }

    else if (conntype == '1' || conntype == '2')
    {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
    }

    else
        return false;

    if (conntype == '2' && !lift2Operational)
        emergencyTripsLeft -= 1;

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int &energy, int &time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount, bool objectives[NUM_OBJECTIVES], int &score)
{

    if (currentFloor > NUM_FLOORS || currentFloor < 1 || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1 || energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
        return false;

    char entity;

    for (int i = 0; i < entityCount; i++)
    {
        entity = roomEntities[currentFloor - 1][currentRoom - 1][i];

        if (entity == ENT_CLUE_4 && !objectives[OBJ_CLUE_4])
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }

        if (entity == ENT_CLUE_2 && !objectives[OBJ_CLUE_2])
        {

            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }

        if (entity == ENT_CLUE_7 && !objectives[OBJ_CLUE_7])
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int &energy, int &time, int &score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int &entityCount, char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor > NUM_FLOORS || currentFloor < 1 || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1 || energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    if (itemSymbol != ENT_MASTER_KEY && itemSymbol != ENT_FUSE && itemSymbol != ENT_LIFT_PASS && itemSymbol != ENT_CAT_CARRIER && itemSymbol != ENT_CABINET_TRAIN_KEY && itemSymbol != ENT_ENERGY_PACK && itemSymbol != ENT_EMERGENCY_TOOLKIT && itemSymbol != ENT_OBSERVATION_TOKEN && itemSymbol != ENT_MEDICAL_KIT && itemSymbol != ENT_EMERGENCY_CARD)
        return false;
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])
        return false;

    int foundIndex = -1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol)
        {
            foundIndex = i;
            break;
        }
    }

    if (foundIndex == -1)
        return false;

    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        return false;

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;

    for (int i = foundIndex; i < entityCount - 1; i++)
    {
        roomEntities[currentFloor - 1][currentRoom - 1][i] = roomEntities[currentFloor - 1][currentRoom - 1][i + 1];
    }
    entityCount--;
    // updating score and objective id theyve been met
    if (itemSymbol == ENT_MASTER_KEY)
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }

    if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }

    if (itemSymbol == ENT_LIFT_PASS)
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    }

    if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
    }

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_ENERGY_PACK)
    {
        energy += BONUS_ENERGY_PACK;
        if (energy > MAX_ENERGY)
            energy = MAX_ENERGY;
    }

    if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        energy += BONUS_EMERGENCY_TOOLKIT;
        if (energy > MAX_ENERGY)
            energy = MAX_ENERGY;
    }

    if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        time += BONUS_OBSERVATION_TOKEN;
        if (time > MAX_TIME)
            time = MAX_TIME;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int &energy, int &time, int &score, char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor > NUM_FLOORS || currentFloor < 1 || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1 || energy < 0 || energy > MAX_ENERGY || time < 0 || time > MAX_TIME || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    if (itemSymbol != ENT_FUSE && itemSymbol != ENT_MEDICAL_KIT && itemSymbol != ENT_CAT_CARRIER)
        return false;

    int foundIndex = -1;
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex == -1)
        return false;

    if (itemSymbol == ENT_FUSE && currentFloor == 3 && currentRoom == 4 && !objectives[OBJ_LIFT2_ACTIVE])
    {
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
            return false;

        objectives[OBJ_LIFT2_ACTIVE] = true;

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    if (itemSymbol == ENT_MEDICAL_KIT && currentFloor == 4 && currentRoom == 1 && !objectives[OBJ_PASSENGER_RESCUED])
    {
        for (int i = foundIndex; i < inventoryCount - 1; i++)
        {
            inventory[i] = inventory[i + 1];
        }
        inventoryCount--;
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER && currentFloor == 3 && currentRoom == 3 && !objectives[OBJ_CAT_SECURED])
    {
        for (int i = foundIndex; i < inventoryCount - 1; i++)
        {
            inventory[i] = inventory[i + 1];
        }
        inventoryCount--;
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    return false;
}

bool handleUnlockCabinetCommand(const char *code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int &score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int &entityCount)
{
    if (currentFloor > NUM_FLOORS || currentFloor < 1 || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1 || objectives[OBJ_CABINET_UNLOCKED])
        return false;

    if (currentFloor != 5 || currentRoom != 1 || code == nullptr)
        return false;

    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
        return false;

    if (!verifyCabinetCode(code, objectives))
        return false;

    bool keyinroom = false;
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == ENT_CABINET_TRAIN_KEY)
        {
            keyinroom = true;
        }
    }
    if (!keyinroom)
    {
        if (entityCount >= MAX_ENTITIES_PER_ROOM)
            return false;
        roomEntities[currentFloor - 1][currentRoom - 1][entityCount] = ENT_CABINET_TRAIN_KEY;
        entityCount++;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    roomEntities[currentFloor - 1][currentRoom - 1][entityCount] = ENT_CABINET_TRAIN_KEY;
    entityCount++;
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (energy <= 0 || time <= 0)
        return true;

    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED])
        return true;

    return false;
}

void runSimulation(int &playerFloor, int &playerRoom,
                   int &energy, int &time, int &score,
                   char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])

{
    int startingfloor, startingroom;
    cout << "Enter starting floor (1-5) and starting room (1-4)" << endl;
    if (!(cin >> startingfloor >> startingroom))
    {
        if (cin.eof())
            return;

        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid input" << endl;
        return;
    }

    if (validateStartingRoom(startingfloor, startingroom, horizontalConn))
    {
        playerFloor = startingfloor;
        playerRoom = startingroom;
    }

    else
    {
        cout << "invalid input starting from floor 1 room 1" << endl;

        playerFloor = 1;
        playerRoom = 1;
    }

    while (!checkEndConditions(energy, time, objectives))
    {
        clearScreen();
        renderAsciiBuilding(playerFloor, playerRoom);

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        renderObjectivesChecklist(objectives);

        renderRoomDetails(playerFloor, playerRoom, roomEntities,
                          entityCounts[playerFloor - 1][playerRoom - 1]);

        string choice;
        cout << "Enter your choice" << endl;
        cout << "1=Move" << endl;
        cout << "2=Inspect" << endl;
        cout << "3=Collect" << endl;
        cout << "4=Use" << endl;
        cout << "5=Unlock Cabinet" << endl;
        cout << "6=Save Game" << endl;
        cout << "7=Load Game" << endl;
        cout << "8=Quit" << endl;

        cin >> choice;

        if (choice != "1" && choice != "2" && choice != "3" && choice != "4" && choice != "5" && choice != "6" && choice != "7" && choice != "8")
        {
            cout << "invalid choice" << endl;
            continue;
        }

        if (choice == "1")
        {
            int targetFloor, targetRoom;
            cout << "Enter target floor (1-5) and room (1-4)" << endl;

            if (!(cin >> targetFloor >> targetRoom))
            {
                if (cin.eof())
                    return;

                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Invalid input" << endl;
            }

            else
            {

                bool lift2operational;

                lift2operational = (objectives[OBJ_LIFT2_ACTIVE]);

                if (handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2operational))
                {
                    cout << "player moved to floor" << playerFloor << "Room" << playerRoom << endl;
                }

                else
                {
                    cout << "movement failed" << endl;
                }
            }
        }

        else if (choice == "2")
        {
            if (handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], objectives, score))
            {
                cout << "inspectection completeted" << endl;
            }

            else
                cout << "inspection failed" << endl;
        }

        else if (choice == "3")
        {
            char itemsymbol;
            cout << "enter an item symbol" << endl;
            cin >> itemsymbol;

            if (handleCollectCommand(itemsymbol, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives))
            {
                cout << "item collected" << endl;
                if (itemsymbol == ENT_EMERGENCY_CARD)
                    emergencyTripsLeft = 3;
            }

            else
                cout << "item not collected" << endl;
        }

        else if (choice == "4")
        {
            char itemsymbol;
            cout << "enter item symbol to use" << endl;
            cin >> itemsymbol;

            if (handleUseCommand(itemsymbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives))
                cout << "item used" << endl;

            else
                cout << "item could not be used" << endl;
        }

        else if (choice == "5")
        {

            char code[4];
            cout << "enter cabinet code" << endl;
            cin.width(4);
            cin >> code;

            if (handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]))
                cout << "cabinet has been unlocked" << endl;

            else
                cout << "cabinet not unlocked" << endl;
        }

        else if (choice == "6")
        {
            if (saveGameStateToFile("./out/savegame.txt", playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))

                cout << "game has been saved" << endl;

            else
                cout << "game could not be saved" << endl;
        }

        else if (choice == "7")
        {
            if (loadGameStateFromFile("./out/savegame.txt", playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
                cout << "game has loaded " << endl;

            else
                cout << "game could not be loaded" << endl;
        }

        else if (choice == "8")
        {
            objectives[OBJ_MISSION_FAILED] = true;
            break;
        }

        if ((energy <= 0 || time <= 0) && objectives[OBJ_MISSION_WON] == false)
        {
            objectives[OBJ_MISSION_FAILED] = true;
            cout << "OUT OF ENERGY OR TIME" << endl;
        }

        if (objectives[OBJ_TRAIN_KEY] && objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED] && objectives[OBJ_FUSE_INSTALLED] && playerFloor == 5 && playerRoom == 2)
        {
            objectives[OBJ_TRAIN_PREPARED] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_MISSION_VICTORY);

            cout << "MISSION WON" << endl;
        }
    }

    writeGameSummaryReport("out/game_summary.txt", score, energy, time, objectives, objectives[OBJ_MISSION_WON]);
    cout << "game summarry saved in game_summary.txt" << endl;
}