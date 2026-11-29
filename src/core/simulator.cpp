#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"

bool handleMoveCommand(int targetFloor, int targetRoom,int& currentFloor, int& currentRoom,int& energy, int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],const char inventory[MAX_INVENTORY_CAPACITY],
     int inventoryCount,int& emergencyTripsLeft, bool lift2Operational)
     {
        if (targetFloor>NUM_FLOORS||targetFloor<1|| currentFloor>NUM_FLOORS||currentFloor<1 ||targetRoom>ROOMS_PER_FLOOR||targetRoom<1||currentRoom>ROOMS_PER_FLOOR||currentRoom<1||
        energy<0||energy>MAX_ENERGY||time<0||time>MAX_TIME||inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY||emergencyTripsLeft<0||emergencyTripsLeft>3)
        return false;

        if(targetFloor==currentFloor&&targetRoom==currentRoom)
        return false;

        char conntype;
        
        if (!isDirectlyConnected(currentFloor,currentRoom,targetFloor,targetRoom,horizontalConn,conntype))
        return false;

        if (!canTraverse(targetFloor,targetRoom,conntype,inventory,inventoryCount,emergencyTripsLeft,lift2Operational))
        return false;

        if(conntype=='D'||conntype=='L'||conntype=='S')
        {
            applyResourceDelta(energy,time,COST_MOVE_ORDINARY_ENERGY,COST_MOVE_ORDINARY_TIME);
        }

        else if(conntype=='W')
        {
            applyResourceDelta(energy,time,COST_MOVE_WINDOW_ENERGY,COST_MOVE_WINDOW_TIME); 
        }

        else if(conntype=='1'||conntype=='2')
        {
            applyResourceDelta(energy,time,COST_MOVE_LIFT_ENERGY,COST_MOVE_LIFT_TIME);
        }
        else
        return false;

        if(conntype=='2'&&!lift2Operational)
        emergencyTripsLeft-=1;

        currentFloor=targetFloor;
        currentRoom=targetRoom;

        return true;


       }



bool handleInspectCommand(int currentFloor, int currentRoom,int& energy, int& time,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCount,bool objectives[NUM_OBJECTIVES], int& score)
{
if (currentFloor>NUM_FLOORS||currentFloor<1||currentRoom>ROOMS_PER_FLOOR||currentRoom<1||energy<0||energy>MAX_ENERGY||time<0||time>MAX_TIME||entityCount<0||entityCount>MAX_ENTITIES_PER_ROOM)
return false;
char entity;



    for(int i=0;i<entityCount;i++)
    {
        entity=roomEntities[currentFloor-1][currentRoom-1][i];
       if (entity==ENT_CLUE_4&&!objectives[OBJ_CLUE_4])
       {
        objectives[OBJ_CLUE_4]=true;
        applyScoreDelta(score,SCORE_CLUE_FOUND);
        }

        if (entity==ENT_CLUE_2&&!objectives[OBJ_CLUE_2])
       {
        objectives[OBJ_CLUE_2]=true;
        applyScoreDelta(score,SCORE_CLUE_FOUND);
       }

       if (entity==ENT_CLUE_7&&!objectives[OBJ_CLUE_7])
       {
        objectives[OBJ_CLUE_7]=true;
        applyScoreDelta(score,SCORE_CLUE_FOUND);
       }
    }
    applyResourceDelta(energy,time,COST_INSPECT_ENERGY,COST_INSPECT_TIME);
    

    return true;
  
}

bool handleCollectCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES])
    {
        if(currentFloor>NUM_FLOORS||currentFloor<1||currentRoom>ROOMS_PER_FLOOR||currentRoom<1||energy<0||energy>MAX_ENERGY||time<0||time>MAX_TIME||entityCount<0||entityCount>MAX_ENTITIES_PER_ROOM||inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
        return false;
        if(itemSymbol!=ENT_MASTER_KEY&&itemSymbol!=ENT_FUSE&&itemSymbol!=ENT_LIFT_PASS&&itemSymbol!=ENT_CAT_CARRIER&&itemSymbol!=ENT_CABINET_TRAIN_KEY&&itemSymbol!=ENT_ENERGY_PACK&&itemSymbol!=ENT_EMERGENCY_TOOLKIT&&itemSymbol!=ENT_OBSERVATION_TOKEN&&itemSymbol!=ENT_MEDICAL_KIT&&itemSymbol!=ENT_EMERGENCY_CARD)
        return false;
        int foundIndex=-1;
        for(int i=0;i<entityCount;i++)
        {
            if(roomEntities[currentFloor-1][currentRoom-1][i]==itemSymbol)
            {
                foundIndex=i;
                break;
            }
        }

        if (foundIndex==-1)
        return false;
         
        if(inventoryCount>=MAX_INVENTORY_CAPACITY)
        return false;
         
        inventory[inventoryCount]=itemSymbol;
        inventoryCount++;

        for(int i=foundIndex;i<entityCount-1;i++)
        {
            roomEntities[currentFloor-1][currentRoom-1][i]=roomEntities[currentFloor-1][currentRoom-1][i+1];
        }
        entityCount--;
        //updating score and objective id theyve been met
        if(itemSymbol==ENT_MASTER_KEY)
        {
            objectives[OBJ_MASTER_KEY]=true;
            applyScoreDelta(score,SCORE_KEY_COLLECT);
            
        }
        if(itemSymbol==ENT_FUSE)
        {
            objectives[OBJ_FUSE_COLLECTED]=true;
        }
        if(itemSymbol==ENT_LIFT_PASS)
        {
            objectives[OBJ_LIFT_PASS]=true;
            applyScoreDelta(score,SCORE_LIFT_PASS);
        }
        if(itemSymbol==ENT_CAT_CARRIER)
        {
            objectives[OBJ_CAT_CARRIER]=true;
        }
        if(itemSymbol==ENT_CABINET_TRAIN_KEY)
        {
            objectives[OBJ_TRAIN_KEY]=true;
            applyScoreDelta(score,SCORE_TRAIN_KEY);
        }
        applyResourceDelta(energy,time,COST_ITEM_PICKUP_ENERGY,COST_ITEM_PICKUP_TIME);

        if(itemSymbol==ENT_ENERGY_PACK)
        {
            energy+=BONUS_ENERGY_PACK;
             if(energy>MAX_ENERGY)
            energy=MAX_ENERGY;
        }
        if(itemSymbol==ENT_EMERGENCY_TOOLKIT)
        {
            energy+=BONUS_EMERGENCY_TOOLKIT;
            if(energy>MAX_ENERGY)
            energy=MAX_ENERGY;
            
        }
        if(itemSymbol==ENT_OBSERVATION_TOKEN)
        {
            time+=BONUS_OBSERVATION_TOKEN;
            if(time>MAX_TIME)
            time=MAX_TIME;
        }
        return true;
    }

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES])
    { if(currentFloor>NUM_FLOORS||currentFloor<1||currentRoom>ROOMS_PER_FLOOR||currentRoom<1||energy<0||energy>MAX_ENERGY||time<0||time>MAX_TIME||inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
       return false;
      
       if(itemSymbol!=ENT_FUSE&&itemSymbol!=ENT_MEDICAL_KIT&&itemSymbol!=ENT_CAT_CARRIER)
        return false;
      
        int foundIndex=-1;
        for(int i=0;i<inventoryCount;i++)
        {
            if(inventory[i]==itemSymbol)
            { 
                foundIndex=i;
                break;
            }
            
        }
         if(foundIndex==-1)
            return false;
      
       if(itemSymbol==ENT_FUSE && currentFloor==3 && currentRoom==4 &&!lift2Operational)
        {
            if(!installFuseControlPanel(inventory,inventoryCount,objectives,score))
                return false;
            lift2Operational=true;
            applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
            return true;
        }

        if(itemSymbol==ENT_MEDICAL_KIT && currentFloor==4 && currentRoom==1 && !objectives[OBJ_PASSENGER_RESCUED])
        { 
            for(int i=foundIndex;i<inventoryCount-1;i++)
            {
                inventory[i]=inventory[i+1];
            }
            inventoryCount--;
            objectives[OBJ_PASSENGER_RESCUED]=true;
            applyScoreDelta(score,SCORE_RESCUE_PASSENGER);
            applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
            return true;
        }           
        
        if(itemSymbol==ENT_CAT_CARRIER && currentFloor==3 && currentRoom==3 && !objectives[OBJ_CAT_SECURED])
        {
            for(int i=foundIndex;i<inventoryCount-1;i++)
            {
                inventory[i]=inventory[i+1];
            }
            inventoryCount--;
            objectives[OBJ_CAT_SECURED]=true;
            applyScoreDelta(score,SCORE_SECURE_CAT);
            applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
            return true;
        }

        return false;
    }

 
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,bool objectives[NUM_OBJECTIVES], int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount) 
    {
        if(currentFloor>NUM_FLOORS||currentFloor<1||currentRoom>ROOMS_PER_FLOOR||currentRoom<1||objectives[OBJ_CABINET_UNLOCKED])
        return false;

       if(currentFloor!=5||currentRoom!=1||code==nullptr)
        return false;
        
        if(!objectives[OBJ_CLUE_4]||!objectives[OBJ_CLUE_2]||!objectives[OBJ_CLUE_7])
        return false;

        if(!verifyCabinetCode(code,objectives))
            return false;

        if(entityCount>=MAX_ENTITIES_PER_ROOM)
            return false;
        
        objectives[OBJ_CABINET_UNLOCKED]=true;
        applyScoreDelta(score,SCORE_CABINET_UNLOCK);

        
        
        roomEntities[currentFloor-1][currentRoom-1][entityCount]=ENT_CABINET_TRAIN_KEY;
        entityCount++;
        return true;        
        

    }