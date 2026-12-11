/*
    Arab Island RP - core: defines, player data, safe helpers.

    Encoding: this source is UTF-8. tools/build-gamemode.ps1 converts it to
    Windows-1256 before compiling, because the Arab Island client reads server
    text as Windows-1256. Never compile these files directly.
*/

#if defined _arab_core_included
    #endinput
#endif
#define _arab_core_included

#define SERVER_NAME         "Arab Island RP"
#define DB_FILE             "arab_rp.db"

// ---- colours ----
#define COLOR_WHITE         0xFFFFFFFF
#define COLOR_GREY          0xAFAFAFFF
#define COLOR_GREEN         0x2EE59DFF
#define COLOR_RED           0xFF3D5EFF
#define COLOR_YELLOW        0xFFD24DFF
#define COLOR_PURPLE        0xB57BFFFF
#define COLOR_BLUE          0x2D8CFFFF
#define COLOR_ME            0xC2A2DAFF
#define COLOR_OOC           0xB4B5B7FF

// ---- dialogs (keep every id unique across modules) ----
#define DIALOG_REGISTER     100
#define DIALOG_LOGIN        101
#define DIALOG_HELP         102

// ---- jobs ----
#define JOB_NONE            0
#define JOB_DELIVERY        1

// ---- tuning ----
#define MAX_LOGIN_TRIES     3
#define START_MONEY         5000
#define DEFAULT_SKIN        60
#define CHAT_RANGE          20.0
#define SHOUT_RANGE         40.0
#define AUTOSAVE_MS         300000

// spawn (Unity Station, Los Santos)
#define SPAWN_X             -148.1
#define SPAWN_Y             719.9
#define SPAWN_Z             8.9
#define SPAWN_A             0.0

enum E_PLAYER
{
    pID,
    bool:pLogged,
    bool:pDialogShown,
    pHash[65],
    pSalt[17],
    pMoney,
    pSkin,
    pJob,
    pDeliveries,
    pAdmin,
    Float:pX,
    Float:pY,
    Float:pZ,
    Float:pA,
    pInterior,
    pLoginTries,
    bool:pWorking,
    pRoute,
    pLinkUntil,
    bool:pSkinChosen,
    pHouse,
    pOrg,
    pLevel,             // 1+, rises with time played (level.inc)
    pPlayMinutes,       // minutes played in total
    pMutedUntil,        // gettime() until the player may chat again (admin /mute)
    pJailMinutes,       // admin jail minutes left (admin.inc)
    bool:pAduty,        // admin on duty (red name, map teleport)
    bool:pFrozen,
    bool:pBetaOk        // tester code checked (beta.inc)
}
new Player[MAX_PLAYERS][E_PLAYER];

// ------------------------------------------------------------------
// The big action button: "#ARACT:<key>" shows it, "#ARACT:" hides it,
// and the button sends "/act". One place keeps the shown key so modules
// never fight over it.
// ------------------------------------------------------------------
forward bool:Interiors_SavePos(playerid);   // interiors.inc

static gActShown[MAX_PLAYERS][12];

stock Act_Set(playerid, const key[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return;
    if (key[0] == '\0' && gActShown[playerid][0] == '\0') return;
    if (key[0] != '\0' && gActShown[playerid][0] != '\0' && !strcmp(key, gActShown[playerid])) return;
    gActShown[playerid][0] = '\0';
    strcat(gActShown[playerid], key, sizeof gActShown[]);
    new msg[24];
    format(msg, sizeof msg, "#ARACT:%s", key);
    SendClientMessage(playerid, -1, msg);
}

stock Act_Reset(playerid)
{
    gActShown[playerid][0] = '\0';
}

// ------------------------------------------------------------------
// Safe helpers (always check ids before indexing arrays)
// ------------------------------------------------------------------

stock bool:IsValidPlayer(playerid)
{
    return (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid));
}

stock bool:IsLogged(playerid)
{
    return IsValidPlayer(playerid) && Player[playerid][pLogged];
}

stock GetName(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof name);
    return name;
}

// "Ahmed_Ali" -> "Ahmed Ali"
stock GetRPName(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof name);
    for (new i = 0; name[i] != '\0'; i++)
    {
        if (name[i] == '_') name[i] = ' ';
    }
    return name;
}

// Firstname_Lastname, letters only, capital first letters
forward bool:IsReservedName(const name[]);

stock bool:IsValidRPName(const name[])
{
    new len = strlen(name), underscore = -1, count = 0;
    for (new i = 0; i < len; i++)
    {
        if (name[i] == '_')
        {
            underscore = i;
            count++;
        }
        else if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= 'A' && name[i] <= 'Z')))
        {
            return false;
        }
    }
    if (count != 1) return false;
    if (underscore < 2 || len - underscore - 1 < 2) return false;
    if (!(name[0] >= 'A' && name[0] <= 'Z')) return false;
    if (!(name[underscore + 1] >= 'A' && name[underscore + 1] <= 'Z')) return false;
    if (IsReservedName(name)) return false;
    return true;
}

// Placeholder / example names (the launcher blocks the same list).
stock bool:IsReservedName(const name[])
{
    static const reserved[][] = {
        "Nick_Name", "Ahmed_Ali", "Player_Name", "First_Last", "Name_Surname",
        "Your_Name", "Test_Test", "Admin_Admin"
    };
    for (new i = 0; i < sizeof reserved; i++)
    {
        if (!strcmp(name, reserved[i], true)) return true;
    }
    return false;
}

stock GenerateSalt(dest[], size)
{
    for (new i = 0; i < size - 1; i++) dest[i] = 'a' + random(26);
    dest[size - 1] = '\0';
}

// Money lives on the server; the client only mirrors it (basic anti-cheat).
stock GiveMoney(playerid, amount)
{
    if (!IsValidPlayer(playerid)) return;
    Player[playerid][pMoney] += amount;
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, Player[playerid][pMoney]);
}

stock ProxMessage(playerid, Float:range, color, const msg[])
{
    if (!IsValidPlayer(playerid)) return;
    new Float:x, Float:y, Float:z, vw = GetPlayerVirtualWorld(playerid);
    GetPlayerPos(playerid, x, y, z);
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i)) continue;
        if (GetPlayerVirtualWorld(i) != vw) continue;
        if (IsPlayerInRangeOfPoint(i, range, x, y, z)) SendClientMessage(i, color, msg);
    }
}

stock SendAdminMessage(color, const msg[])
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsLogged(i) && (Player[i][pAdmin] > 0 || IsPlayerAdmin(i))) SendClientMessage(i, color, msg);
    }
}

// Kick after the message reaches the client.
forward DelayedKick(playerid);
public DelayedKick(playerid)
{
    if (IsPlayerConnected(playerid)) Kick(playerid);
    return 1;
}

stock KickEx(playerid)
{
    SetTimerEx("DelayedKick", 500, false, "i", playerid);
}

// "/cmd params" -> cmd, params
stock SplitCommand(const cmdtext[], cmd[], cmdSize, params[], paramsSize)
{
    cmd[0] = '\0';
    params[0] = '\0';
    new space = strfind(cmdtext, " ");
    if (space == -1)
    {
        strcat(cmd, cmdtext, cmdSize);
    }
    else
    {
        strmid(cmd, cmdtext, 0, space, cmdSize);
        strmid(params, cmdtext, space + 1, strlen(cmdtext), paramsSize);
    }
}

// n-th word of src (0-based, split on spaces) -> dest; returns false if missing
stock bool:GetToken(const src[], index, dest[], size)
{
    dest[0] = '\0';
    new i = 0, len = strlen(src), n = 0;
    while (i < len)
    {
        while (i < len && src[i] == ' ') i++;
        if (i >= len) break;
        new start = i;
        while (i < len && src[i] != ' ') i++;
        if (n == index)
        {
            strmid(dest, src, start, i, size);
            return true;
        }
        n++;
    }
    return false;
}

// everything after the n-th word (for reasons / messages)
stock GetRest(const src[], index, dest[], size)
{
    dest[0] = '\0';
    new i = 0, len = strlen(src), n = 0;
    while (i < len && n < index)
    {
        while (i < len && src[i] == ' ') i++;
        while (i < len && src[i] != ' ') i++;
        n++;
    }
    while (i < len && src[i] == ' ') i++;
    if (i < len) strmid(dest, src, i, len, size);
}

// player id or part of a name -> playerid (INVALID_PLAYER_ID if none / several)
stock FindPlayer(const text[])
{
    if (text[0] == '\0') return INVALID_PLAYER_ID;
    new bool:digits = true;
    for (new i = 0; text[i] != '\0'; i++) if (text[i] < '0' || text[i] > '9') { digits = false; break; }
    if (digits)
    {
        new id = strval(text);
        return (id >= 0 && id < MAX_PLAYERS && IsPlayerConnected(id)) ? id : INVALID_PLAYER_ID;
    }
    new found = INVALID_PLAYER_ID;
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsPlayerConnected(i)) continue;
        new name[MAX_PLAYER_NAME + 1];
        GetPlayerName(i, name, sizeof name);
        if (strfind(name, text, true) != -1)
        {
            if (found != INVALID_PLAYER_ID) return INVALID_PLAYER_ID;
            found = i;
        }
    }
    return found;
}
