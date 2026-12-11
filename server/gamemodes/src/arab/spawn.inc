/*
    Arab Island RP - spawn choice after login.

    The client shows interfaces/spawn (cards with a live camera preview) when
    the server sends "#ARUI:spawn|<flags>". The screen answers with
        /spawnsel <key>   preview (moves the camera)
        /spawnat  <key>   spawn there
    keys: last, station, park0..park2, house, org
    House and organisation stay locked until those systems give the player one
    (accounts.house / accounts.org).
*/

#if defined _arab_spawn_included
    #endinput
#endif
#define _arab_spawn_included

enum E_SPAWN_POINT
{
    Float:spX, Float:spY, Float:spZ, Float:spA,
    Float:spCamX, Float:spCamY, Float:spCamZ
}

// main spawn in the capital: open to everyone
static const Float:gStation[E_SPAWN_POINT] = {-148.1, 719.9, 8.9, 0.0, -148.1, 700.0, 16.0}; // capital street (Arab Island); the camera sits south of the spawn, looking north

static bool:gChoosing[MAX_PLAYERS];

stock bool:Spawn_IsChoosing(playerid)
{
    return gChoosing[playerid];
}

// called by accounts.inc right after a successful login / register
stock Spawn_AfterLogin(playerid)
{
    License_Load(playerid);
    if (!Player[playerid][pSkinChosen])
    {
        SkinSel_Start(playerid);
        return;
    }
    Spawn_ShowMenu(playerid);
}

stock Spawn_ShowMenu(playerid)
{
    gChoosing[playerid] = true;
    TogglePlayerSpectating(playerid, true);
    SetPlayerVirtualWorld(playerid, 0);

    new hasLast = !(Player[playerid][pX] == 0.0 && Player[playerid][pY] == 0.0) && Player[playerid][pInterior] == 0;
    new msg[96];
    format(msg, sizeof msg, "#ARUI:spawn|last=%d,house=%d,org=%d,parks=%d",
        hasLast, Player[playerid][pHouse] > 0, Player[playerid][pOrg] > 0, Parking_Count());
    SendClientMessage(playerid, -1, msg);
    SetTimerEx("Spawn_FirstPreview", 600, false, "ii", playerid, hasLast);
}

forward Spawn_FirstPreview(playerid, hasLast);
public Spawn_FirstPreview(playerid, hasLast)
{
    if (gChoosing[playerid]) Spawn_Preview(playerid, hasLast ? "last" : "station");
    return 1;
}

static Spawn_Resolve(playerid, const key[], &Float:x, &Float:y, &Float:z, &Float:a)
{
    if (!strcmp(key, "last", true))
    {
        if (Player[playerid][pX] == 0.0 && Player[playerid][pY] == 0.0) return 0;
        x = Player[playerid][pX]; y = Player[playerid][pY]; z = Player[playerid][pZ]; a = Player[playerid][pA];
        return 1;
    }
    if (!strcmp(key, "station", true))
    {
        x = gStation[spX]; y = gStation[spY]; z = gStation[spZ]; a = gStation[spA];
        return 1;
    }
    if (!strcmp(key, "park", true, 4))
    {
        new idx = strval(key[4]);
        return Parking_GetSpawn(idx, x, y, z, a);
    }
    // house / org: locked until those systems exist
    return 0;
}

stock Spawn_Preview(playerid, const key[])
{
    new Float:x, Float:y, Float:z, Float:a;
    if (!Spawn_Resolve(playerid, key, x, y, z, a)) return 0;
    // look at the spot from above and behind, like a postcard
    new Float:cx = x - 30.0 * floatsin(-a + 35.0, degrees);
    new Float:cy = y - 30.0 * floatcos(-a + 35.0, degrees);
    InterpolateCameraPos(playerid, cx, cy, z + 55.0, cx, cy, z + 24.0, 1800, CAMERA_MOVE);
    InterpolateCameraLookAt(playerid, x, y, z + 6.0, x, y, z + 0.8, 1800, CAMERA_MOVE);
    return 1;
}

stock Spawn_At(playerid, const key[])
{
    new Float:x, Float:y, Float:z, Float:a;
    if (!strcmp(key, "house", true) || !strcmp(key, "org", true))
    {
        SendClientMessage(playerid, COLOR_GREY, !strcmp(key, "house", true)
            ? "لا تملك منزلًا بعد." : "لست عضوًا في منظمة بعد.");
        return 1;
    }
    if (!Spawn_Resolve(playerid, key, x, y, z, a))
    {
        x = gStation[spX]; y = gStation[spY]; z = gStation[spZ]; a = gStation[spA];
    }
    if (strcmp(key, "last", true)) Player[playerid][pInterior] = 0;

    gChoosing[playerid] = false;
    SendClientMessage(playerid, -1, "#ARUI:close");
    SetSpawnInfo(playerid, NO_TEAM, Player[playerid][pSkin], x, y, z, a,
        WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, false);

    if (!strcmp(key, "park", true, 4))
    {
        SetTimerEx("Parking_WelcomeMenu", 1500, false, "ii", playerid, strval(key[4]));
    }
    return 1;
}

stock Spawn_OnDisconnect(playerid)
{
    gChoosing[playerid] = false;
}

stock Spawn_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/spawnsel", true))
    {
        if (gChoosing[playerid]) Spawn_Preview(playerid, params);
        return 1;
    }
    if (!strcmp(cmd, "/spawnat", true))
    {
        if (gChoosing[playerid]) Spawn_At(playerid, params);
        return 1;
    }
    return 0;
}
