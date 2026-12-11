/*
    Arab Island RP - gamemode (open.mp)

    Modules (gamemodes/src/arab):
      core.inc          defines, player data, safe helpers
      database.inc      SQLite (scriptfiles/arab_rp.db): accounts, owned cars
      accounts.inc      register / login (the app answers automatically)
      skinsel.inc       character choice on the first login
      spawn.inc         spawn choice screen (last place, station, parkings, ...)
      parking.inc       parkings: rent a scooter, take out your own car
      dealer.inc        car dealership (screen with the 3D car, colours, buy)
      catalog.inc       car list (generated from mods/vehicles/catalog.json)
      chat.inc          roleplay chat, /help, /stats
      job_delivery.inc  delivery job (Mule)
      job_cargo.inc     goods transport job (Datsun, boxes by hand)
      admin.inc         admin commands
      mods.inc          vehicle mod names
      vehicles.inc      /v and /dv test vehicles
      hud.inc           HUD needs sync + menu commands (/mv /gps /anim ...)
      inventory.inc     bag (inventory) shown by the client's bag screen
      interiors.inc     walk-in buildings: 24/7, clothes, bar, police, hospital

    Build with tools/build-gamemode.ps1 (converts UTF-8 -> Windows-1256 and
    compiles to gamemodes/arab_rp.amx). Arabic text is shown correctly by the
    Arab Island client.
*/

#include <open.mp>

#include "arab/core.inc"
#include "arab/database.inc"
#include "arab/keys.inc"
#include "arab/mods.inc"
#include "arab/accounts.inc"
#include "arab/skinsel.inc"
#include "arab/parking.inc"
#include "arab/spawn.inc"
#include "arab/dealer.inc"
#include "arab/chat.inc"
#include "arab/license.inc"
#include "arab/job_delivery.inc"
#include "arab/places.inc"
#include "arab/job_cargo.inc"
#include "arab/level.inc"
#include "arab/beta.inc"
#include "arab/admin.inc"
#include "arab/vehicles.inc"
#include "arab/hud.inc"
#include "arab/inventory.inc"
#include "arab/interiors.inc"
#include "arab/cinema.inc"
#include "arab/phone.inc"
// #include "arab/voice.inc"   // voice chat off: the client voice module corrupts memory (crashes), see voice.inc

main()
{
    print("\n  " SERVER_NAME " - gamemode loaded\n");
}

public OnGameModeInit()
{
    SetGameModeText("Roleplay");
    UsePlayerPedAnims();
    DisableInteriorEnterExits();
    EnableStuntBonusForAll(false);
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_OFF);
    SetNameTagDrawDistance(20.0);

    AddPlayerClass(DEFAULT_SKIN, SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A,
        WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);

    Database_Init();
    License_Init();
    Delivery_Init();
    Cargo_Init();
    Parking_Init();
    Parking_StartCarButtons();
    Dealer_Init();
    Hud_Init();
    Inventory_Init();
    Interiors_Init();
    Beta_Init();
    Level_Init();
    Admin_Init();

    SetTimer("SaveAllPlayers", AUTOSAVE_MS, true);
    return 1;
}

public OnGameModeExit()
{
    SaveAllPlayers();
    Database_Close();
    return 1;
}

public OnPlayerConnect(playerid)
{
    Accounts_OnConnect(playerid);
    Act_Reset(playerid);
    // Voice_OnConnect(playerid);
    SetPlayerColor(playerid, 0xFFFFFFFF);
    if (IsPlayerConnected(playerid)) Admin_CheckBan(playerid);
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    // don't overwrite the last position with the spawn-screen camera spot
    if (!Spawn_IsChoosing(playerid)) SavePlayer(playerid);
    Delivery_Stop(playerid);
    Cargo_OnDisconnect(playerid);
    License_OnDisconnect(playerid);
    Dealer_OnDisconnect(playerid);
    Parking_OnDisconnect(playerid);
    SkinSel_OnDisconnect(playerid);
    Spawn_OnDisconnect(playerid);
    Vehicles_DestroyTest(playerid);
    Hud_OnDisconnect(playerid);
    Inventory_OnDisconnect(playerid);
    Interiors_OnDisconnect(playerid);
    Phone_OnDisconnect(playerid);
    Admin_OnDisconnect(playerid);
    Beta_OnDisconnect(playerid);
    Keys_OnDisconnect(playerid);
    Cine_OnDisconnect(playerid);
    // Voice_OnDisconnect(playerid);
    Player[playerid][pLogged] = false;
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    Accounts_OnRequestClass(playerid);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    return Player[playerid][pLogged] ? 1 : 0;
}

new gFixPoseLeft[MAX_PLAYERS], gFixPoseTimer[MAX_PLAYERS];

public OnPlayerSpawn(playerid)
{
    Cine_Stop(playerid);
    Accounts_OnSpawn(playerid);
    if (IsLogged(playerid))
    {
        Hud_OnSpawn(playerid);
        Inventory_OnSpawn(playerid);
        Interiors_OnSpawn(playerid);
        Phone_OnSpawn(playerid);
        Parking_OnSpawn(playerid);
        Dealer_OnSpawn(playerid);
        License_OnSpawn(playerid);
        Level_Apply(playerid);
        Admin_OnSpawn(playerid);
    }
    // mod skins show their raw (lying) pose until the first animation update:
    // play the idle once right after the spawn (and after spawn.inc moves the player)
    gFixPoseLeft[playerid] = 16; // every 500 ms for 8 s (spawn screens can move the player late)
    if (!gFixPoseTimer[playerid]) gFixPoseTimer[playerid] = SetTimerEx("Spawn_FixPose", 500, true, "i", playerid);
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (Accounts_OnDialog(playerid, dialogid, response, inputtext)) return 1;
    if (Beta_OnDialog(playerid, dialogid, response, inputtext)) return 1;
    if (Delivery_OnDialog(playerid, dialogid, response, listitem)) return 1;
    if (Parking_OnDialog(playerid, dialogid, response, listitem)) return 1;
    if (Hud_OnDialog(playerid, dialogid, response, listitem, inputtext)) return 1;
    if (Inventory_OnDialog(playerid, dialogid, response, listitem)) return 1;
    if (Interiors_OnDialog(playerid, dialogid, response, listitem)) return 1;
    if (dialogid == DIALOG_HELP || dialogid == DIALOG_AHELP) return 1;
    return 0;
}

public OnPlayerText(playerid, text[])
{
    if (IsLogged(playerid) && Admin_IsMuted(playerid)) return 0;
    if (IsLogged(playerid) && Phone_OnText(playerid, text)) return 0;
    return Chat_OnText(playerid, text);
}

public OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (newstate == PLAYER_STATE_DRIVER) Keys_OnDriver(playerid, GetPlayerVehicleID(playerid));
    return 1;
}

public OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)
{
    Admin_OnClickMap(playerid, fX, fY, fZ);
    return 1;
}

public OnPlayerEnterCheckpoint(playerid)
{
    if (Cargo_OnCheckpoint(playerid)) return 1;
    if (Hud_OnCheckpoint(playerid)) return 1;
    if (Delivery_OnCheckpoint(playerid)) return 1;
    DisablePlayerCheckpoint(playerid);   // plain "go here" markers (/dealer, /cargo, /job)
    return 1;
}

public OnPlayerEnterRaceCheckpoint(playerid)
{
    License_OnRaceCheckpoint(playerid);
    return 1;
}

public OnPlayerPickUpPickup(playerid, pickupid)
{
    Interiors_OnPickup(playerid, pickupid);
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!IsLogged(playerid)) return 1;

    new cmd[32], params[128];
    SplitCommand(cmdtext, cmd, sizeof cmd, params, sizeof params);

    // screens first (they run before the player is spawned)
    if (SkinSel_OnCommand(playerid, cmd, params)) return 1;
    if (Spawn_OnCommand(playerid, cmd, params)) return 1;
    if (Accounts_OnCommand(playerid, cmd, params)) return 1;
    if (Beta_OnCommand(playerid, cmd, params)) return 1;
    if (Spawn_IsChoosing(playerid)) return 1;

    if (Dealer_OnCommand(playerid, cmd, params)) return 1;
    if (Parking_OnCommand(playerid, cmd)) return 1;
    if (Parking_CarCommand(playerid, cmd)) return 1;
    if (License_OnCommand(playerid, cmd)) return 1;
    if (Cargo_OnCommand(playerid, cmd, params)) return 1;
    if (Chat_OnCommand(playerid, cmd, params)) return 1;
    if (Delivery_OnCommand(playerid, cmd)) return 1;
    if (Admin_OnCommand(playerid, cmd, params)) return 1;
    if (Level_OnCommand(playerid, cmd)) return 1;
    if (Cine_OnCommand(playerid, cmd, params)) return 1;
    if (Vehicles_OnCommand(playerid, cmd, params)) return 1;
    if (Hud_OnCommand(playerid, cmd, params)) return 1;
    if (Inventory_OnCommand(playerid, cmd, params)) return 1;
    if (Interiors_OnCommand(playerid, cmd, params)) return 1;
    if (Phone_OnCommand(playerid, cmd, params)) return 1;

    SendClientMessage(playerid, COLOR_GREY, "أمر غير معروف. اكتب /help");
    return 1;
}

forward Spawn_FixPose(playerid);
public Spawn_FixPose(playerid)
{
    if (!IsPlayerConnected(playerid) || --gFixPoseLeft[playerid] <= 0)
    {
        KillTimer(gFixPoseTimer[playerid]); gFixPoseTimer[playerid] = 0;
        return 0;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || GetPlayerSpecialAction(playerid) != SPECIAL_ACTION_NONE) return 1;
    // only while standing still: a real animation would be cut otherwise
    new Float:vx, Float:vy, Float:vz; GetPlayerVelocity(playerid, vx, vy, vz);
    if (vx * vx + vy * vy > 0.0004) return 1;
    // only a player with NO animation (the T-pose this fixes): an animation the player
    // started (sitting, etc.) was cut for everyone by this SYNC_ALL idle stance
    if (GetPlayerAnimationIndex(playerid) != 0) return 1;
    ApplyAnimation(playerid, "PED", "IDLE_STANCE", 4.1, false, false, false, false, 1, SYNC_ALL);
    return 1;
}
