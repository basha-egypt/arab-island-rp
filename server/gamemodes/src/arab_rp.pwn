/*
    Arab Island RP - gamemode (open.mp)

    Modules (gamemodes/src/arab):
      core.inc          defines, player data, safe helpers
      database.inc      SQLite accounts
      accounts.inc      register / login / spawn
      chat.inc          roleplay chat, /help, /stats
      job_delivery.inc  delivery job
      admin.inc         admin commands
      mods.inc          vehicle / skin mod registry

    Build with tools/build-gamemode.ps1 (converts UTF-8 -> Windows-1256 and
    compiles to gamemodes/arab_rp.amx). Arabic text is shown correctly by the
    Arab Island client.
*/

#include <open.mp>

#include "arab/core.inc"
#include "arab/database.inc"
#include "arab/accounts.inc"
#include "arab/chat.inc"
#include "arab/job_delivery.inc"
#include "arab/admin.inc"
#include "arab/mods.inc"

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
    Delivery_Init();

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
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    SavePlayer(playerid);
    Delivery_Stop(playerid);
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

public OnPlayerSpawn(playerid)
{
    Accounts_OnSpawn(playerid);
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (Accounts_OnDialog(playerid, dialogid, response, inputtext)) return 1;
    if (dialogid == DIALOG_HELP) return 1;
    return 0;
}

public OnPlayerText(playerid, text[])
{
    return Chat_OnText(playerid, text);
}

public OnPlayerEnterCheckpoint(playerid)
{
    Delivery_OnCheckpoint(playerid);
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!IsLogged(playerid)) return 1;

    new cmd[32], params[128];
    SplitCommand(cmdtext, cmd, sizeof cmd, params, sizeof params);

    if (Chat_OnCommand(playerid, cmd, params)) return 1;
    if (Delivery_OnCommand(playerid, cmd)) return 1;
    if (Admin_OnCommand(playerid, cmd, params)) return 1;

    SendClientMessage(playerid, COLOR_GREY, "أمر غير معروف. اكتب /help");
    return 1;
}
