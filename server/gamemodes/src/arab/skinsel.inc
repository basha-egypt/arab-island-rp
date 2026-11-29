/*
    Arab Island RP - character choice on the first login.

    The player stands in a small "studio" (an actor in a private virtual
    world, camera in front of it). The client screen interfaces/skin sends
        /skinsel next | prev | male | female | ok
    and the server swaps the actor skin. Nothing here needs the player to be
    spawned, so nobody can walk around before choosing.
*/

#if defined _arab_skinsel_included
    #endinput
#endif
#define _arab_skinsel_included

// studio: Grove Street cul-de-sac (quiet, open, good light)
#define STUDIO_X        2495.0
#define STUDIO_Y        -1687.0
#define STUDIO_Z        13.52

static const gMaleSkins[] = { 60 };     // Jenya (mods/skins/omyst)
static const gFemaleSkins[] = { 56 };   // Shizuko (mods/skins/ofyst)

static gActor[MAX_PLAYERS] = { INVALID_ACTOR_ID, ... };
static gIndex[MAX_PLAYERS];
static bool:gFemale[MAX_PLAYERS];
static bool:gActive[MAX_PLAYERS];

static CurrentSkin(playerid)
{
    return gFemale[playerid] ? gFemaleSkins[gIndex[playerid]] : gMaleSkins[gIndex[playerid]];
}

static SkinCount(playerid)
{
    return gFemale[playerid] ? sizeof gFemaleSkins : sizeof gMaleSkins;
}

static SkinSel_Refresh(playerid)
{
    if (gActor[playerid] != INVALID_ACTOR_ID) DestroyActor(gActor[playerid]);
    gActor[playerid] = CreateActor(CurrentSkin(playerid), STUDIO_X, STUDIO_Y, STUDIO_Z, 0.0);
    SetActorVirtualWorld(gActor[playerid], 3000 + playerid);
    ApplyActorAnimation(gActor[playerid], "PED", "IDLE_STANCE", 4.1, true, false, false, false, 0);

    new msg[64];
    format(msg, sizeof msg, "#ARUI:skin|i=%d,n=%d,f=%d,s=%d",
        gIndex[playerid] + 1, SkinCount(playerid), gFemale[playerid], CurrentSkin(playerid));
    SendClientMessage(playerid, -1, msg);
}

stock SkinSel_Start(playerid)
{
    gActive[playerid] = true;
    gIndex[playerid] = 0;
    gFemale[playerid] = false;
    TogglePlayerSpectating(playerid, true);
    SetPlayerVirtualWorld(playerid, 3000 + playerid);
    SkinSel_Refresh(playerid);
    // the client resets the camera when spectating starts, so place it a moment later
    SetTimerEx("SkinSel_Camera", 600, false, "i", playerid);
    SendClientMessage(playerid, COLOR_PURPLE, "اختر شكل شخصيتك. يمكنك تغييره لاحقًا من متاجر الملابس.");
}

forward SkinSel_Camera(playerid);
public SkinSel_Camera(playerid)
{
    if (!gActive[playerid]) return 0;
    // camera in front of the actor (actor faces north, away from the houses)
    SetPlayerCameraPos(playerid, STUDIO_X - 0.6, STUDIO_Y + 3.6, STUDIO_Z + 0.55);
    SetPlayerCameraLookAt(playerid, STUDIO_X, STUDIO_Y, STUDIO_Z + 0.05);
    return 1;
}

static SkinSel_Finish(playerid)
{
    gActive[playerid] = false;
    Player[playerid][pSkin] = CurrentSkin(playerid);
    Player[playerid][pSkinChosen] = true;
    if (gActor[playerid] != INVALID_ACTOR_ID)
    {
        DestroyActor(gActor[playerid]);
        gActor[playerid] = INVALID_ACTOR_ID;
    }
    new query[96];
    format(query, sizeof query, "UPDATE accounts SET skin=%d, skin_chosen=1 WHERE id=%d",
        Player[playerid][pSkin], Player[playerid][pID]);
    DBExec(query);
    SetPlayerVirtualWorld(playerid, 0);
    Spawn_ShowMenu(playerid);
}

stock SkinSel_OnDisconnect(playerid)
{
    gActive[playerid] = false;
    if (gActor[playerid] != INVALID_ACTOR_ID)
    {
        DestroyActor(gActor[playerid]);
        gActor[playerid] = INVALID_ACTOR_ID;
    }
}

stock SkinSel_OnCommand(playerid, const cmd[], const params[])
{
    if (strcmp(cmd, "/skinsel", true)) return 0;
    if (!gActive[playerid]) return 1;

    if (!strcmp(params, "next", true))
    {
        gIndex[playerid] = (gIndex[playerid] + 1) % SkinCount(playerid);
    }
    else if (!strcmp(params, "prev", true))
    {
        gIndex[playerid] = (gIndex[playerid] + SkinCount(playerid) - 1) % SkinCount(playerid);
    }
    else if (!strcmp(params, "male", true) || !strcmp(params, "female", true))
    {
        new bool:female = !strcmp(params, "female", true);
        if (female == gFemale[playerid]) return 1;
        gFemale[playerid] = female;
        gIndex[playerid] = 0;
    }
    else if (!strcmp(params, "ok", true))
    {
        SkinSel_Finish(playerid);
        return 1;
    }
    else return 1;

    SkinSel_Refresh(playerid);
    return 1;
}
