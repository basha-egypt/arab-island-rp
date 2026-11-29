/*
    Arab Island RP - driving licence.

    /licence (or /رخصة via /license) at the training centre (City Hall, car
    licence icon on the map): pay $500, get a temporary Honda Civic (mod 566)
    and follow the red markers through the city. You fail if you leave the
    car, wreck it (health under 700) or speed more than three times. Passing
    saves the licence in the database (accounts.license).

    Jobs that need driving call License_Has(playerid) before they start.
*/

#if defined _arab_license_included
    #endinput
#endif
#define _arab_license_included

#define LIC_X           1481.0
#define LIC_Y           -1771.0
#define LIC_Z           18.80
#define LIC_CAR_X       1482.0
#define LIC_CAR_Y       -1738.0
#define LIC_CAR_Z       13.55
#define LIC_CAR_A       270.0
#define LIC_MODEL       566         // Honda Civic Type R mod
#define LIC_PRICE       500
#define LIC_SPEED_KMH   90.0
#define LIC_ICON        36

static const Float:gRoute[][3] =
{
    // a ~1 km loop on real roads (built from the game road nodes, a marker at every turn)
    {1429.4, -1702.2, 13.38},
    {1429.4, -1571.0, 13.25},
    {1484.8, -1440.8, 13.38},
    {1631.1, -1440.9, 13.38},
    {1657.9, -1569.2, 13.38},
    {1529.5, -1612.4, 13.38},
    {1499.5, -1732.2, 13.38}
};

static gTestCar[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gStep[MAX_PLAYERS] = { -1, ... };
static gWarnings[MAX_PLAYERS];
static gTestTimer[MAX_PLAYERS];
static bool:gHasLicense[MAX_PLAYERS];

stock bool:License_Has(playerid)
{
    return gHasLicense[playerid];
}

stock bool:License_InTest(playerid)
{
    return gStep[playerid] >= 0;
}

stock License_Init()
{
    DBExec("ALTER TABLE accounts ADD COLUMN license INTEGER DEFAULT 0");
    CreatePickup(1239, 1, LIC_X, LIC_Y, LIC_Z, 0);
    Create3DTextLabel("مركز تدريب القيادة\nرخصة القيادة 500$\nاقترب واضغط الزر", COLOR_BLUE, LIC_X, LIC_Y, LIC_Z + 0.6, 15.0, 0);
}

stock License_Load(playerid)
{
    gHasLicense[playerid] = false;
    new query[80];
    format(query, sizeof query, "SELECT license FROM accounts WHERE id=%d", Player[playerid][pID]);
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r != DBResult:0)
    {
        if (DB_GetRowCount(r) > 0) gHasLicense[playerid] = DB_GetFieldInt(r, 0) != 0;
        DB_FreeResultSet(r);
    }
}

stock License_OnSpawn(playerid)
{
    SetPlayerMapIcon(playerid, 31, LIC_X, LIC_Y, LIC_Z, LIC_ICON, 0, MAPICON_GLOBAL);
}

static License_End(playerid, bool:passed, const reason[])
{
    if (gTestTimer[playerid]) { KillTimer(gTestTimer[playerid]); gTestTimer[playerid] = 0; }
    if (gTestCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gTestCar[playerid]);
        gTestCar[playerid] = INVALID_VEHICLE_ID;
    }
    gStep[playerid] = -1;
    DisablePlayerRaceCheckpoint(playerid);
    if (!IsPlayerConnected(playerid)) return;

    if (passed)
    {
        gHasLicense[playerid] = true;
        new query[80];
        format(query, sizeof query, "UPDATE accounts SET license=1 WHERE id=%d", Player[playerid][pID]);
        DBExec(query);
        SendClientMessage(playerid, COLOR_GREEN, "مبروك! نجحت وحصلت على رخصة القيادة. يمكنك الآن العمل في وظائف القيادة.");
    }
    else
    {
        new msg[144];
        format(msg, sizeof msg, "رسبت في اختبار القيادة: %s. يمكنك إعادة الاختبار من مركز التدريب.", reason);
        SendClientMessage(playerid, COLOR_RED, msg);
    }
    SetPlayerPos(playerid, LIC_X, LIC_Y + 2.0, LIC_Z);
}

static License_ShowStep(playerid)
{
    new s = gStep[playerid], last = sizeof gRoute - 1;
    new CP_TYPE:type = s == last ? CP_TYPE_GROUND_FINISH : CP_TYPE_GROUND_NORMAL;
    new nx = s == last ? s : s + 1;
    SetPlayerRaceCheckpoint(playerid, type, gRoute[s][0], gRoute[s][1], gRoute[s][2],
        gRoute[nx][0], gRoute[nx][1], gRoute[nx][2], 7.0);
}

forward License_Tick(playerid);
public License_Tick(playerid)
{
    if (gStep[playerid] < 0) return 0;
    new vid = gTestCar[playerid];
    if (GetPlayerVehicleID(playerid) != vid) { License_End(playerid, false, "نزلت من سيارة الاختبار"); return 0; }

    new Float:hp;
    GetVehicleHealth(vid, hp);
    if (hp < 700.0) { License_End(playerid, false, "اصطدمت بالسيارة"); return 0; }

    new Float:vx, Float:vy, Float:vz;
    GetVehicleVelocity(vid, vx, vy, vz);
    new Float:kmh = floatsqroot(vx * vx + vy * vy + vz * vz) * 180.0;
    if (kmh > LIC_SPEED_KMH)
    {
        gWarnings[playerid]++;
        if (gWarnings[playerid] > 3) { License_End(playerid, false, "تجاوزت السرعة أكثر من مرة"); return 0; }
        new msg[96];
        format(msg, sizeof msg, "خفّف السرعة! الحد %.0f كم/س (تنبيه %d من 3)", LIC_SPEED_KMH, gWarnings[playerid]);
        SendClientMessage(playerid, COLOR_YELLOW, msg);
    }
    return 1;
}

// called from OnPlayerEnterRaceCheckpoint
stock License_OnRaceCheckpoint(playerid)
{
    if (gStep[playerid] < 0) return 0;
    if (GetPlayerVehicleID(playerid) != gTestCar[playerid]) return 1;
    gStep[playerid]++;
    if (gStep[playerid] >= sizeof gRoute)
    {
        License_End(playerid, true, "");
        return 1;
    }
    PlayerPlaySound(playerid, 1137, 0.0, 0.0, 0.0);
    License_ShowStep(playerid);
    return 1;
}

stock License_OnCommand(playerid, const cmd[])
{
    if (strcmp(cmd, "/license", true) && strcmp(cmd, "/licence", true)) return 0;
    return License_Start(playerid);
}

stock License_Start(playerid)
{
    if (gHasLicense[playerid]) return SendClientMessage(playerid, COLOR_GREY, "لديك رخصة قيادة بالفعل."), 1;
    if (gStep[playerid] >= 0) return SendClientMessage(playerid, COLOR_GREY, "أنت في الاختبار الآن، اتبع النقاط."), 1;
    if (!IsPlayerInRangeOfPoint(playerid, 4.0, LIC_X, LIC_Y, LIC_Z))
    {
        SetPlayerCheckpoint(playerid, LIC_X, LIC_Y, LIC_Z, 2.0);
        return SendClientMessage(playerid, COLOR_GREY, "توجّه إلى مركز تدريب القيادة (النقطة الحمراء) واكتب /license."), 1;
    }
    if (Player[playerid][pMoney] < LIC_PRICE) return SendClientMessage(playerid, COLOR_RED, "رسوم الاختبار 500$ ولا تملكها."), 1;

    new vid = CreateVehicle(LIC_MODEL, LIC_CAR_X, LIC_CAR_Y, LIC_CAR_Z + 0.4, LIC_CAR_A, 1, 1, -1);
    if (vid == INVALID_VEHICLE_ID) return SendClientMessage(playerid, COLOR_RED, "لا توجد سيارة اختبار متاحة الآن."), 1;
    GiveMoney(playerid, -LIC_PRICE);
    SetVehicleNumberPlate(vid, "TEST");
    gTestCar[playerid] = vid;
    Keys_SetOwner(vid, playerid);
    gStep[playerid] = 0;
    gWarnings[playerid] = 0;
    PutPlayerInVehicle(playerid, vid, 0);
    License_ShowStep(playerid);
    gTestTimer[playerid] = SetTimerEx("License_Tick", 1000, true, "i", playerid);
    SendClientMessage(playerid, COLOR_BLUE, "بدأ اختبار القيادة: اتبع النقاط الحمراء، ولا تتجاوز 90 كم/س، وتجنّب الاصطدام.");
    return 1;
}

stock License_OnDisconnect(playerid)
{
    if (gStep[playerid] >= 0) License_End(playerid, false, "");
    gHasLicense[playerid] = false;
}
