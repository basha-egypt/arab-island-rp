/*
    Arab Island RP - car keys and the lock / unlock button.

    Every vehicle the server makes gets a key holder:
      - a bought car (parking.inc)              -> its owner (key item in the bag)
      - job vehicles (cargo truck, delivery van,
        driving test car, rented scooter, /v)    -> the player using it, while it exists
      - public vehicles (admin /veh)             -> nobody; whoever drives one
                                                   holds a temporary key until
                                                   someone else drives it
    Only the key holder (or an admin on duty) can lock / unlock a car, so nobody
    can lock another player's car or job vehicle. A locked car cannot be entered.
*/

#if defined _arab_keys_included
    #endinput
#endif
#define _arab_keys_included

static gVehOwner[MAX_VEHICLES] = { INVALID_PLAYER_ID, ... };
static gVehTemp[MAX_VEHICLES] = { INVALID_PLAYER_ID, ... };

static bool:Keys_ValidVehicle(vehicleid)
{
    return vehicleid > 0 && vehicleid < MAX_VEHICLES && IsValidVehicle(vehicleid);
}

// call right after CreateVehicle (INVALID_PLAYER_ID = public vehicle)
stock Keys_SetOwner(vehicleid, playerid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES) return;
    gVehOwner[vehicleid] = playerid;
    gVehTemp[vehicleid] = INVALID_PLAYER_ID;
    // a new car always starts unlocked
    new bool:engine, bool:lights, bool:alarm, bool:doors, bool:bonnet, bool:boot, bool:objective;
    GetVehicleParamsEx(vehicleid, engine, lights, alarm, doors, bonnet, boot, objective);
    SetVehicleParamsEx(vehicleid, engine, lights, alarm, false, bonnet, boot, objective);
}

stock bool:Keys_CanUse(playerid, vehicleid)
{
    if (!Keys_ValidVehicle(vehicleid)) return false;
    if (Player[playerid][pAduty]) return true;
    if (gVehOwner[vehicleid] == playerid) return true;
    return gVehOwner[vehicleid] == INVALID_PLAYER_ID && gVehTemp[vehicleid] == playerid;
}

// OnPlayerStateChange -> driver: a public car's driver gets its temporary key
stock Keys_OnDriver(playerid, vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES) return;
    if (gVehOwner[vehicleid] == INVALID_PLAYER_ID) gVehTemp[vehicleid] = playerid;
}

stock Keys_OnDisconnect(playerid)
{
    new top = MAX_VEHICLES - 1;
    for (new v = 1; v <= top && v < MAX_VEHICLES; v++)
    {
        if (gVehTemp[v] == playerid) gVehTemp[v] = INVALID_PLAYER_ID;
        // job vehicles are destroyed by their modules; never leave a key behind
        if (gVehOwner[v] == playerid) gVehOwner[v] = INVALID_PLAYER_ID;
    }
}

// the car this player holds the key of: the one they sit in, or the nearest within range
stock Keys_Nearest(playerid, Float:range)
{
    new cur = GetPlayerVehicleID(playerid);
    if (cur && Keys_CanUse(playerid, cur)) return cur;

    new best = INVALID_VEHICLE_ID, Float:bestd = range * range;
    new Float:px, Float:py, Float:pz, Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, px, py, pz);
    new top = MAX_VEHICLES - 1, vw = GetPlayerVirtualWorld(playerid);
    for (new v = 1; v <= top && v < MAX_VEHICLES; v++)
    {
        if (gVehOwner[v] != playerid && gVehTemp[v] != playerid) continue;
        if (!IsValidVehicle(v) || GetVehicleVirtualWorld(v) != vw) continue;
        GetVehiclePos(v, x, y, z);
        new Float:d = (x - px) * (x - px) + (y - py) * (y - py) + (z - pz) * (z - pz);
        if (d < bestd) { bestd = d; best = v; }
    }
    return best;
}

stock bool:Keys_IsLocked(vehicleid)
{
    new bool:engine, bool:lights, bool:alarm, bool:doors, bool:bonnet, bool:boot, bool:objective;
    GetVehicleParamsEx(vehicleid, engine, lights, alarm, doors, bonnet, boot, objective);
    return doors;
}

stock Keys_ToggleLock(playerid)
{
    new vid = Keys_Nearest(playerid, 6.0);
    if (vid == INVALID_VEHICLE_ID)
        return SendClientMessage(playerid, COLOR_GREY, "لا توجد بقربك سيارة تملك مفتاحها. لا يمكنك قفل سيارة غيرك أو فتحها."), 1;
    new bool:engine, bool:lights, bool:alarm, bool:doors, bool:bonnet, bool:boot, bool:objective;
    GetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
    doors = !doors;
    SetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
    PlayerPlaySound(playerid, 1145, 0.0, 0.0, 0.0);
    SendClientMessage(playerid, doors ? COLOR_RED : COLOR_GREEN, doors ? "قُفلت السيارة." : "فُتحت السيارة.");
    return 1;
}
