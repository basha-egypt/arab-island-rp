/*
    Arab Island RP - car dealership.

    /dealer at the dealership ($ icon on the map) opens interfaces/dealer.
    The car on display is a real vehicle in a private virtual world, with the
    camera turning around it. The screen sends:
        /dlr i <index>        show catalog car <index> (same order as catalog.inc)
        /dlr c <c1> <c2>      paint colours
        /dlr buy              buy the car on display (server checks money)
        /dlr x                leave
    Prices come from catalog.inc only; the screen never sends a price.
*/

#if defined _arab_dealer_included
    #endinput
#endif
#define _arab_dealer_included

#define DEALER_X        2140.6      // Coutt and Schutz used-car lot (Jefferson)
#define DEALER_Y        -1145.6
#define DEALER_Z        24.78
#define SHOW_X          2146.0      // display spot in the lot (private world)
#define SHOW_Y          -1152.0
#define SHOW_Z          24.5
#define SHOW_A          195.0       // front of the car faces the showroom camera
#define DEALER_ICON     52          // $ icon

static gShowCar[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gShowIdx[MAX_PLAYERS];
static gShowC1[MAX_PLAYERS] = { 1, ... };
static gShowC2[MAX_PLAYERS] = { 1, ... };
static bool:gInShop[MAX_PLAYERS];

stock Dealer_Init()
{
    CreatePickup(1274, 1, DEALER_X, DEALER_Y, DEALER_Z, 0);
    Create3DTextLabel("معرض السيارات\nاقترب واضغط زر الدخول", COLOR_GREEN, DEALER_X, DEALER_Y, DEALER_Z + 0.6, 15.0, 0);
}

stock Dealer_OnSpawn(playerid)
{
    SetPlayerMapIcon(playerid, 30, DEALER_X, DEALER_Y, DEALER_Z, DEALER_ICON, 0, MAPICON_GLOBAL);
}

forward Dealer_DropOld(vid);
public Dealer_DropOld(vid)
{
    DestroyVehicle(vid);
    return 1;
}

static Dealer_ShowCar(playerid)
{
    // the new car gets a new id; the old one is removed a moment later (the client also
    // hides a removed car for a few frames before destroying it)
    new old = gShowCar[playerid];
    gShowCar[playerid] = INVALID_VEHICLE_ID;
    if (old != INVALID_VEHICLE_ID)
    {
        SetVehicleVirtualWorld(old, 9999);       // gone from view at once, no overlap with the new car
        SetTimerEx("Dealer_DropOld", 300, false, "i", old);
    }
    new idx = gShowIdx[playerid];
    gShowCar[playerid] = CreateVehicle(gCatalog[idx][ctModel], SHOW_X, SHOW_Y, SHOW_Z + 0.4, SHOW_A,
        gShowC1[playerid], gShowC2[playerid], -1);
    Mods_FixColors(gShowCar[playerid]);
    if (gShowCar[playerid] != INVALID_VEHICLE_ID)
    {
        SetVehicleVirtualWorld(gShowCar[playerid], 4000 + playerid);
        // headlights stay off: a showroom car destroyed with its lights on corrupted the
        // client (freed light/marker models, random crashes on next/next)
        SetVehicleParamsEx(gShowCar[playerid], false, false, false, true, false, false, false);
    }
}

// The showroom page covers the right side (info panel) and the bottom (car cards).
// The camera stands back and looks a little to the right of and below the car, so
// the car sits whole in the free middle-left part of the screen.
static Dealer_CamAt(Float:t, &Float:cx, &Float:cy, &Float:cz, &Float:lx, &Float:ly, &Float:lz)
{
    new Float:d = 12.0;
    cx = SHOW_X + d * floatsin(t, degrees);
    cy = SHOW_Y + d * floatcos(t, degrees);
    cz = SHOW_Z + 2.6;
    // right of the view direction = (-cos t, sin t)
    lx = SHOW_X - 3.2 * floatcos(t, degrees);
    ly = SHOW_Y + 3.2 * floatsin(t, degrees);
    lz = SHOW_Z - 1.0;
}

static Dealer_Camera(playerid)
{
    // A fixed camera (no slow move): the client's interpolated camera, while showroom cars
    // are created and destroyed, corrupted the game's memory (random crashes on next/next).
    new Float:cx, Float:cy, Float:cz, Float:lx, Float:ly, Float:lz;
    Dealer_CamAt(160.0, cx, cy, cz, lx, ly, lz);
    SetPlayerCameraPos(playerid, cx, cy, cz);
    SetPlayerCameraLookAt(playerid, lx, ly, lz, CAMERA_CUT);
}

static Dealer_Push(playerid)
{
    new msg[96];
    format(msg, sizeof msg, "#ARUI:dealer|money=%d,i=%d,c1=%d,c2=%d,cars=%d",
        Player[playerid][pMoney], gShowIdx[playerid], gShowC1[playerid], gShowC2[playerid], Parking_OwnedCount(playerid));
    SendClientMessage(playerid, -1, msg);
}

static Float:gShopBack[MAX_PLAYERS][4];

static Dealer_Enter(playerid)
{
    gInShop[playerid] = true;
    // the player stands behind the camera while in the showroom (not in the shot)
    GetPlayerPos(playerid, gShopBack[playerid][0], gShopBack[playerid][1], gShopBack[playerid][2]);
    GetPlayerFacingAngle(playerid, gShopBack[playerid][3]);
    SetPlayerPos(playerid, SHOW_X + 16.0 * floatsin(165.0, degrees), SHOW_Y + 16.0 * floatcos(165.0, degrees), SHOW_Z + 0.3);
    gShowIdx[playerid] = 0;
    gShowC1[playerid] = 1; gShowC2[playerid] = 1;
    SetPlayerVirtualWorld(playerid, 4000 + playerid);
    TogglePlayerControllable(playerid, false);
    Dealer_ShowCar(playerid);
    Dealer_Camera(playerid);
    Dealer_Push(playerid);
}

static Dealer_Leave(playerid)
{
    if (!gInShop[playerid]) return;
    gInShop[playerid] = false;
    if (gShowCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gShowCar[playerid]);
        gShowCar[playerid] = INVALID_VEHICLE_ID;
    }
    SendClientMessage(playerid, -1, "#ARUI:close");
    SetPlayerVirtualWorld(playerid, 0);
    if (IsPlayerConnected(playerid) && gShopBack[playerid][0] != 0.0)
    {
        SetPlayerPos(playerid, gShopBack[playerid][0], gShopBack[playerid][1], gShopBack[playerid][2]);
        SetPlayerFacingAngle(playerid, gShopBack[playerid][3]);
    }
    TogglePlayerControllable(playerid, true);
    SetCameraBehindPlayer(playerid);
}

static Dealer_Buy(playerid)
{
    new idx = gShowIdx[playerid], price = gCatalog[idx][ctPrice];
    if (Parking_OwnedCount(playerid) >= MAX_OWNED_CARS)
        return SendClientMessage(playerid, COLOR_RED, "لديك 5 سيارات، وهذا هو الحد الأقصى."), 1;
    if (Player[playerid][pMoney] < price)
        return SendClientMessage(playerid, COLOR_RED, "لا يكفي مالك لشراء هذه السيارة."), 1;

    GiveMoney(playerid, -price);
    new query[160];
    format(query, sizeof query, "INSERT INTO owned_vehicles (owner, model, c1, c2) VALUES (%d, %d, %d, %d)",
        Player[playerid][pID], gCatalog[idx][ctModel], gShowC1[playerid], gShowC2[playerid]);
    DBExec(query);
    SavePlayer(playerid);

    new row = 0, DBResult:r = DB_ExecuteQuery(gDB, "SELECT last_insert_rowid()");
    if (r != DBResult:0) { if (DB_GetRowCount(r) > 0) row = DB_GetFieldInt(r, 0); DB_FreeResultSet(r); }

    new msg[128];
    format(msg, sizeof msg, "مبروك! اشتريت %s بمبلغ $%d. ستجدها في أي موقف (/parking).", gCatalog[idx][ctName], price);
    SendClientMessage(playerid, COLOR_GREEN, msg);
    if (Inventory_Give(playerid, "carkey", 1)) SendClientMessage(playerid, COLOR_BLUE, "وُضع مفتاح السيارة في حقيبتك. استخدمه أو زر القفل لقفل سيارتك وفتحها.");

    new c1 = gShowC1[playerid], c2 = gShowC2[playerid], model = gCatalog[idx][ctModel];
    Dealer_Leave(playerid);
    Parking_SpawnOwnCar(playerid, row, model, c1, c2, SHOW_X, SHOW_Y + 6.0, SHOW_Z, SHOW_A);
    return 1;
}

stock Dealer_TryEnter(playerid)
{
    if (gInShop[playerid]) return;
    if (IsPlayerInAnyVehicle(playerid)) { SendClientMessage(playerid, COLOR_GREY, "انزل من السيارة أولًا."); return; }
    Dealer_Enter(playerid);
}

stock Dealer_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/dealer", true))
    {
        if (!IsPlayerInRangeOfPoint(playerid, 5.0, DEALER_X, DEALER_Y, DEALER_Z))
        {
            SetPlayerCheckpoint(playerid, DEALER_X, DEALER_Y, DEALER_Z, 3.0);
            return SendClientMessage(playerid, COLOR_GREY, "اذهب إلى معرض السيارات (النقطة الحمراء) واكتب /dealer."), 1;
        }
        if (IsPlayerInAnyVehicle(playerid)) return SendClientMessage(playerid, COLOR_GREY, "انزل من السيارة أولًا."), 1;
        Dealer_Enter(playerid);
        return 1;
    }
    if (strcmp(cmd, "/dlr", true)) return 0;
    if (!gInShop[playerid]) return 1;

    if (params[0] == 'i')
    {
        new idx = strval(params[2]);
        if (idx < 0 || idx >= CATALOG_SIZE) return 1;
        gShowIdx[playerid] = idx;
        Dealer_ShowCar(playerid);
        Dealer_Camera(playerid);
    }
    else if (params[0] == 'c')
    {
        new c2 = 1, space = strfind(params, " ", false, 2);
        new c1 = strval(params[2]);
        if (space != -1) c2 = strval(params[space + 1]);
        if (c1 < 0 || c1 > 255 || c2 < 0 || c2 > 255) return 1;
        gShowC1[playerid] = c1; gShowC2[playerid] = c2;
        if (gShowCar[playerid] != INVALID_VEHICLE_ID) ChangeVehicleColours(gShowCar[playerid], c1, c2);
        return 1;
    }
    else if (!strcmp(params, "buy", true)) return Dealer_Buy(playerid);
    else if (params[0] == 'x') { Dealer_Leave(playerid); return 1; }
    return 1;
}

stock Dealer_OnDisconnect(playerid)
{
    if (gShowCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gShowCar[playerid]);
        gShowCar[playerid] = INVALID_VEHICLE_ID;
    }
    gInShop[playerid] = false;
}
