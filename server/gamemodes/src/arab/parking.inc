/*
    Arab Island RP - parkings (car icon on the map) and owned cars.

    At a parking (/parking, or right after spawning there):
      - rent a scooter for $10 (removed when you rent again, /unrent or leave)
      - take out one of your own cars (bought at the dealership)
    Only one of your own cars is out at a time; taking another one parks the
    first. Owned cars live in the owned_vehicles table.
*/

#if defined _arab_parking_included
    #endinput
#endif
#define _arab_parking_included

#define DIALOG_PARKING      120
#define DIALOG_MYCARS       121
#define RENT_MODEL          462     // Faggio
#define RENT_PRICE          10
#define MAX_OWNED_CARS      5
#define PARKING_ICON        55      // car icon on the radar / map

enum E_PARKING
{
    pkName[32],
    Float:pkX, Float:pkY, Float:pkZ, Float:pkA,      // where the player stands
    Float:pkCarX, Float:pkCarY, Float:pkCarZ, Float:pkCarA   // where cars appear
}

static const gParkings[][E_PARKING] =
{
    {"Capital",         -105.8, 906.9, 7.0, 90.0,      -113.8, 906.9, 6.9, 90.0},    // public parking, capital
    {"Pyramids",        -1023.4, -477.9, 33.8, 90.0,   -1015.4, -477.9, 33.6, 90.0}, // pyramids area
    {"Airport",         1018.3, 1023.4, 28.4, 90.0,    1026.3, 1023.4, 28.2, 90.0}   // international airport
};

static gRentCar[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gOwnCar[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gOwnCarRow[MAX_PLAYERS];
static gMenuPark[MAX_PLAYERS];
static gCarRows[MAX_PLAYERS][MAX_OWNED_CARS];
static gCarButtons[MAX_PLAYERS] = { -1, ... };

stock Parking_Count()
{
    return sizeof gParkings;
}

stock Parking_GetSpawn(idx, &Float:x, &Float:y, &Float:z, &Float:a)
{
    if (idx < 0 || idx >= sizeof gParkings) return 0;
    x = gParkings[idx][pkX]; y = gParkings[idx][pkY]; z = gParkings[idx][pkZ]; a = gParkings[idx][pkA];
    return 1;
}

stock Parking_Init()
{
    for (new i = 0; i < sizeof gParkings; i++)
    {
        CreatePickup(1080, 1, gParkings[i][pkX], gParkings[i][pkY], gParkings[i][pkZ], 0);
        Create3DTextLabel("موقف السيارات\nاقترب واضغط الزر", COLOR_BLUE, gParkings[i][pkX], gParkings[i][pkY], gParkings[i][pkZ] + 0.6, 15.0, 0);
    }
}

stock Parking_OnSpawn(playerid)
{
    for (new i = 0; i < sizeof gParkings; i++)
    {
        SetPlayerMapIcon(playerid, 20 + i, gParkings[i][pkX], gParkings[i][pkY], gParkings[i][pkZ], PARKING_ICON, 0, MAPICON_GLOBAL);
    }
}

static Parking_Nearest(playerid, Float:range)
{
    for (new i = 0; i < sizeof gParkings; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, range, gParkings[i][pkX], gParkings[i][pkY], gParkings[i][pkZ])) return i;
    }
    return -1;
}

static Parking_ShowMenu(playerid, idx)
{
    gMenuPark[playerid] = idx;
    new title[64];
    format(title, sizeof title, "موقف %s", gParkings[idx][pkName]);
    ShowPlayerDialog(playerid, DIALOG_PARKING, DIALOG_STYLE_LIST, title,
        "استئجار دراجة ($10)\nسحب سيارتي\nإرجاع السيارة أو الدراجة", "اختيار", "إغلاق");
}

forward Parking_WelcomeMenu(playerid, idx);
public Parking_WelcomeMenu(playerid, idx)
{
    if (!IsLogged(playerid) || idx < 0 || idx >= sizeof gParkings) return 0;
    Parking_ShowMenu(playerid, idx);
    return 1;
}

static DestroyRent(playerid)
{
    if (gRentCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gRentCar[playerid]);
        gRentCar[playerid] = INVALID_VEHICLE_ID;
    }
}

static StoreOwnCar(playerid)
{
    if (gOwnCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gOwnCar[playerid]);
        gOwnCar[playerid] = INVALID_VEHICLE_ID;
    }
}

// shared with dealer.inc: put a freshly bought / taken-out car in the world
stock Parking_SpawnOwnCar(playerid, row, model, c1, c2, Float:x, Float:y, Float:z, Float:a)
{
    StoreOwnCar(playerid);
    new vid = CreateVehicle(model, x, y, z + 0.3, a, c1, c2, -1);
    if (vid == INVALID_VEHICLE_ID) return INVALID_VEHICLE_ID;
    Mods_FixColors(vid);
    SetVehicleNumberPlate(vid, "ARAB");
    Keys_SetOwner(vid, playerid);
    gOwnCar[playerid] = vid;
    gOwnCarRow[playerid] = row;
    PutPlayerInVehicle(playerid, vid, 0);
    return vid;
}

stock Parking_OwnedCount(playerid)
{
    new query[96], count = 0;
    format(query, sizeof query, "SELECT COUNT(*) FROM owned_vehicles WHERE owner=%d", Player[playerid][pID]);
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r != DBResult:0)
    {
        if (DB_GetRowCount(r) > 0) count = DB_GetFieldInt(r, 0);
        DB_FreeResultSet(r);
    }
    return count;
}

static ShowMyCars(playerid)
{
    new query[96];
    format(query, sizeof query, "SELECT id, model FROM owned_vehicles WHERE owner=%d ORDER BY id LIMIT %d",
        Player[playerid][pID], MAX_OWNED_CARS);
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r == DBResult:0) return 0;

    new list[MAX_OWNED_CARS * 40], line[48], rows = DB_GetRowCount(r);
    for (new i = 0; i < MAX_OWNED_CARS; i++) gCarRows[playerid][i] = 0;
    for (new i = 0; i < rows && i < MAX_OWNED_CARS; i++)
    {
        gCarRows[playerid][i] = DB_GetFieldInt(r, 0);
        new model = DB_GetFieldInt(r, 1), idx = Catalog_FindModel(model);
        if (i) strcat(list, "\n");
        if (idx >= 0) format(line, sizeof line, "%s", gCatalog[idx][ctName]);
        else format(line, sizeof line, "Car %d", model);
        strcat(list, line);
        DB_SelectNextRow(r);
    }
    DB_FreeResultSet(r);
    if (rows == 0)
    {
        SendClientMessage(playerid, COLOR_GREY, "لا تملك سيارات. اشترِ واحدة من معرض السيارات (علامة $ في الخريطة).");
        return 1;
    }
    ShowPlayerDialog(playerid, DIALOG_MYCARS, DIALOG_STYLE_LIST, "سياراتي", list, "إخراج", "رجوع");
    return 1;
}

static TakeOutCar(playerid, row)
{
    new query[96];
    format(query, sizeof query, "SELECT model, c1, c2 FROM owned_vehicles WHERE id=%d AND owner=%d", row, Player[playerid][pID]);
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r == DBResult:0) return 0;
    if (DB_GetRowCount(r) == 0) { DB_FreeResultSet(r); return 0; }
    new model = DB_GetFieldInt(r, 0), c1 = DB_GetFieldInt(r, 1), c2 = DB_GetFieldInt(r, 2);
    DB_FreeResultSet(r);

    new p = gMenuPark[playerid];
    if (Parking_SpawnOwnCar(playerid, row, model, c1, c2,
        gParkings[p][pkCarX], gParkings[p][pkCarY], gParkings[p][pkCarZ], gParkings[p][pkCarA]) == INVALID_VEHICLE_ID)
    {
        SendClientMessage(playerid, COLOR_RED, "تعذّر إخراج السيارة الآن، حاول بعد قليل.");
        return 1;
    }
    SendClientMessage(playerid, COLOR_GREEN, "أُخرجت سيارتك من الموقف. حافظ عليها!");
    return 1;
}

stock Parking_OnDialog(playerid, dialogid, response, listitem)
{
    if (dialogid == DIALOG_PARKING)
    {
        if (!response) return 1;
        new p = gMenuPark[playerid];
        if (p < 0 || p >= sizeof gParkings || !IsPlayerInRangeOfPoint(playerid, 25.0, gParkings[p][pkX], gParkings[p][pkY], gParkings[p][pkZ]))
            return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون في الموقف."), 1;

        if (listitem == 0)
        {
            if (Player[playerid][pMoney] < RENT_PRICE)
                return SendClientMessage(playerid, COLOR_RED, "لا تملك 10$."), 1;
            DestroyRent(playerid);
            new vid = CreateVehicle(RENT_MODEL, gParkings[p][pkCarX], gParkings[p][pkCarY], gParkings[p][pkCarZ] + 0.3, gParkings[p][pkCarA], 1, 1, -1);
            if (vid == INVALID_VEHICLE_ID) return SendClientMessage(playerid, COLOR_RED, "لا توجد دراجات متاحة الآن."), 1;
            GiveMoney(playerid, -RENT_PRICE);
            gRentCar[playerid] = vid;
            Keys_SetOwner(vid, playerid);
            PutPlayerInVehicle(playerid, vid, 0);
            SendClientMessage(playerid, COLOR_GREEN, "استأجرت دراجة مقابل 10$. أعدها من قائمة الموقف عند الانتهاء.");
        }
        else if (listitem == 1) ShowMyCars(playerid);
        else
        {
            if (gOwnCar[playerid] == INVALID_VEHICLE_ID)
            {
                if (gRentCar[playerid] == INVALID_VEHICLE_ID)
                    return SendClientMessage(playerid, COLOR_GREY, "ليست لديك سيارة خارج الموقف."), 1;
                DestroyRent(playerid);
                return SendClientMessage(playerid, COLOR_GREEN, "أعدت الدراجة المستأجرة."), 1;
            }
            StoreOwnCar(playerid);
            SendClientMessage(playerid, COLOR_GREEN, "أعدت سيارتك إلى الموقف.");
        }
        return 1;
    }
    if (dialogid == DIALOG_MYCARS)
    {
        if (!response) { Parking_ShowMenu(playerid, gMenuPark[playerid]); return 1; }
        if (listitem >= 0 && listitem < MAX_OWNED_CARS && gCarRows[playerid][listitem] > 0)
            TakeOutCar(playerid, gCarRows[playerid][listitem]);
        return 1;
    }
    return 0;
}

stock Parking_OnCommand(playerid, const cmd[])
{
    if (!strcmp(cmd, "/parking", true))
    {
        new p = Parking_Nearest(playerid, 6.0);
        if (p == -1)
        {
            SendClientMessage(playerid, COLOR_GREY, "توجّه إلى أقرب موقف (علامة السيارة في الخريطة) واكتب /parking.");
            return 1;
        }
        Parking_ShowMenu(playerid, p);
        return 1;
    }
    if (!strcmp(cmd, "/unrent", true))
    {
        if (gRentCar[playerid] == INVALID_VEHICLE_ID) return SendClientMessage(playerid, COLOR_GREY, "ليست لديك دراجة مستأجرة."), 1;
        DestroyRent(playerid);
        SendClientMessage(playerid, COLOR_GREY, "أعدت الدراجة.");
        return 1;
    }
    return 0;
}

stock Parking_OnDisconnect(playerid)
{
    DestroyRent(playerid);
    StoreOwnCar(playerid);
    gCarButtons[playerid] = -1;
}

// ------------------------------------------------------------------
// Car buttons on the HUD: lock / unlock (owner only) and headlights.
// The client shows them when the server sends "#ARVEH:<lock>,<lights>".
// ------------------------------------------------------------------


forward Parking_CarButtonsTimer();
public Parking_CarButtonsTimer()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i)) continue;
        Cargo_IdleCheck(i);
        new flags = (Keys_Nearest(i, 6.0) != INVALID_VEHICLE_ID ? 1 : 0) | (GetPlayerState(i) == PLAYER_STATE_DRIVER ? 2 : 0);
        if (flags == gCarButtons[i]) continue;
        gCarButtons[i] = flags;
        new msg[16];
        format(msg, sizeof msg, "#ARVEH:%d,%d", flags & 1, (flags >> 1) & 1);
        SendClientMessage(i, -1, msg);
    }
    return 1;
}

stock Parking_StartCarButtons()
{
    SetTimer("Parking_CarButtonsTimer", 700, true);
}

stock Parking_CarCommand(playerid, const cmd[])
{
    if (!strcmp(cmd, "/lock", true))
    {
        return Keys_ToggleLock(playerid);
    }
    if (!strcmp(cmd, "/lights", true))
    {
        if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
            return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون السائق."), 1;
        new vid = GetPlayerVehicleID(playerid);
        new bool:engine, bool:lights, bool:alarm, bool:doors, bool:bonnet, bool:boot, bool:objective;
        GetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
        lights = !lights;
        SetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
        return 1;
    }
    return 0;
}

stock Parking_Near(playerid, Float:range)
{
    return Parking_Nearest(playerid, range);
}

stock Parking_OpenNear(playerid)
{
    new p = Parking_Nearest(playerid, 6.0);
    if (p != -1) Parking_ShowMenu(playerid, p);
}
