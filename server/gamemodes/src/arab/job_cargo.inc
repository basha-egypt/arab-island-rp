/*
    Arab Island RP - goods transport job with an Isuzu D-Max (model 422) or a
    Toyota Hilux (model 554), both from mods/vehicles.

    No typed commands: everything is on screen.
      1. At the warehouse a button opens the job menu (#ARUI:cargo): pick the
         D-Max or the Hilux and start.
      2. Orders come on the phone ("طلبات الشحن" app): shop, boxes, pay.
      3. Near the pallets the action button says "take a box": the player bends
         down and lifts it (CARRY liftup), then walks with it (carry pose).
      4. At the tailgate the button says "load": he puts it down (CARRY putdwn)
         and the box appears in its place on the bed. Bed slots were measured on
         each model: 2 x 2 on the floor and 2 on top of the front row.
      5. Drive to the shop, then the same in reverse: take a box off the bed,
         carry it to the shop door, put it down. Paid when the order is done.
    The player is frozen during the lift / put-down so the animation is never
    cut, and the carry pose is put back if anything clears it.

    The client shows the action button on "#ARACT:<key>" and sends "/act".
*/

#if defined _arab_job_cargo_included
    #endinput
#endif
#define _arab_job_cargo_included

#define CARGO_BOX_MODEL     1220
#define CARGO_BOXES         8           // 4 on the bed floor, 4 on top of them
#define CARGO_ORDERS        4
#define CARGO_LIFT_MS       1000
#define CARGO_PUT_MS        900

// warehouse (Ocean Docks, next to the delivery depot)
#define CARGO_X             -2554.6
#define CARGO_Y             1023.4
#define CARGO_Z             6.4
#define PALLET_X            -2557.6
#define PALLET_Y            1030.4
#define PALLET_Z            6.4
#define PALLET_FLOOR        5.4       // the dock floor at the pallet (measured)
#define TRUCK_X             -2545.6      // open yard east of the dock (2186,-2256 is on a barrier)
#define TRUCK_Y             1018.4
#define TRUCK_Z             6.45
#define TRUCK_A             0.0

// the two job pickups: model, bed floor z, front row y, rear row y, tailgate y
static const gCargoCar[2] = { 422, 554 };
static const Float:gCargoBed[2][4] =
{
    { -0.23, -1.70, -2.32, -3.25 },   // Isuzu D-Max 2018
    { -0.18, -1.80, -2.42, -3.30 }    // Toyota Hilux 2004
};
#define BOX_HALF_H          0.31
#define BOX_COL_X           0.33

// shops that take deliveries: truck stop, then the door
static const Float:gShops[][6] =
{
    {1.9, 719.9, 4.95,         1.9, 727.0, 4.97},         // capital, east
    {-101.7, 862.6, 6.36,      -101.7, 869.6, 6.36},      // capital, north
    {-264.6, 804.5, 9.74,      -264.6, 811.5, 9.73},      // capital, north-west
    {-250.0, 645.8, 10.49,     -250.0, 652.8, 10.49},     // capital, west
    {-101.7, 577.2, 7.55,      -101.7, 584.2, 7.73}       // capital, south
};

// is the player standing at a shop door? (inventory.inc: /buy)
stock bool:Cargo_NearShop(playerid, Float:range)
{
    if (GetPlayerVirtualWorld(playerid) != 0) return false;
    for (new i = 0; i < sizeof gShops; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, range, gShops[i][3], gShops[i][4], gShops[i][5])) return true;
    }
    return false;
}

enum { CARGO_IDLE, CARGO_NOORDER, CARGO_LOADING, CARGO_DRIVING, CARGO_UNLOADING }
enum { ACT_NONE, ACT_MENU, ACT_TAKE, ACT_LOAD, ACT_UNLOAD, ACT_DELIVER, ACT_WAIT }
static const gActKey[][] = { "", "menu", "take", "load", "unload", "deliver", "wait" };

static gState[MAX_PLAYERS];
static gCar[MAX_PLAYERS];                       // 0 D-Max, 1 Hilux
static gTruck[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gLoaded[MAX_PLAYERS];                    // boxes on the bed
static gNeed[MAX_PLAYERS];                      // boxes in the order
static gDelivered[MAX_PLAYERS];
static gBoxObj[MAX_PLAYERS][CARGO_BOXES];
static bool:gCarrying[MAX_PLAYERS];
static bool:gBusy[MAX_PLAYERS];
static gShop[MAX_PLAYERS];
static gPay[MAX_PLAYERS];
static gTimer[MAX_PLAYERS];
static gEarned[MAX_PLAYERS];
static gLastAct[MAX_PLAYERS];
static gOrder[MAX_PLAYERS][CARGO_ORDERS][3];    // shop, boxes, pay

stock Cargo_Init()
{
    CreatePickup(1239, 1, CARGO_X, CARGO_Y, CARGO_Z, 0);
    Create3DTextLabel("نقل البضائع\nإيسوزو دي ماكس / هايلكس", COLOR_YELLOW, CARGO_X, CARGO_Y, CARGO_Z + 0.6, 15.0, 0);
    // the pallet stands on the loading dock (floor PALLET_FLOOR, higher than the street):
    // the boxes were placed for the street and sat inside the dock floor
    CreateObject(1271, PALLET_X, PALLET_Y, PALLET_FLOOR, 0.0, 0.0, 0.0);
    CreateObject(CARGO_BOX_MODEL, PALLET_X + 0.7, PALLET_Y, PALLET_FLOOR + BOX_HALF_H, 0.0, 0.0, 10.0);
    CreateObject(CARGO_BOX_MODEL, PALLET_X - 0.7, PALLET_Y, PALLET_FLOOR + BOX_HALF_H, 0.0, 0.0, -8.0);
    CreateObject(CARGO_BOX_MODEL, PALLET_X + 0.7, PALLET_Y, PALLET_FLOOR + BOX_HALF_H * 3.0, 0.0, 0.0, 4.0);
    Create3DTextLabel("الصناديق", COLOR_WHITE, PALLET_X, PALLET_Y, PALLET_FLOOR + 1.6, 12.0, 0);
}

// ---------------------------------------------------------------- helpers

static Cargo_SlotPos(playerid, slot, &Float:x, &Float:y, &Float:z)
{
    new c = gCar[playerid];
    new Float:floorZ = gCargoBed[c][0] + BOX_HALF_H;
    x = (slot % 2) ? BOX_COL_X : -BOX_COL_X;
    // bottom layer: 0-1 front row, 2-3 rear row; top layer (on top of them): 4-5 front, 6-7 rear
    new Float:topZ = floorZ + 2.0 * BOX_HALF_H - 0.02;
    if (slot < 2)       { y = gCargoBed[c][1]; z = floorZ; }
    else if (slot < 4)  { y = gCargoBed[c][2]; z = floorZ; }
    else if (slot < 6)  { y = gCargoBed[c][1]; z = topZ; }
    else                { y = gCargoBed[c][2]; z = topZ; }
}

static Cargo_ShowCarry(playerid, bool:hold)
{
    gCarrying[playerid] = hold;
    if (hold)
    {
        // box held in both hands in front of the chest
        SetPlayerAttachedObject(playerid, 9, CARGO_BOX_MODEL, 5, 0.137, 0.177, 0.151, 96.3, 185.3, 20.3, 0.7, 0.8, 0.7);
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CARRY);
    }
    else
    {
        RemovePlayerAttachedObject(playerid, 9);
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
    }
}

static Cargo_ClearBed(playerid)
{
    for (new i = 0; i < CARGO_BOXES; i++)
    {
        if (gBoxObj[playerid][i] != INVALID_OBJECT_ID)
        {
            DestroyObject(gBoxObj[playerid][i]);
            gBoxObj[playerid][i] = INVALID_OBJECT_ID;
        }
    }
    gLoaded[playerid] = 0;
}

// world position just behind the tailgate
static Cargo_Tailgate(playerid, &Float:x, &Float:y, &Float:z)
{
    new Float:a, Float:back = -gCargoBed[gCar[playerid]][3];
    GetVehiclePos(gTruck[playerid], x, y, z);
    GetVehicleZAngle(gTruck[playerid], a);
    x += back * floatsin(a, degrees);
    y -= back * floatcos(a, degrees);
}

static bool:NearTailgate(playerid)
{
    if (gTruck[playerid] == INVALID_VEHICLE_ID) return false;
    new Float:x, Float:y, Float:z;
    Cargo_Tailgate(playerid, x, y, z);
    return IsPlayerInRangeOfPoint(playerid, 1.7, x, y, z);
}

static Cargo_SendAct(playerid, act)
{
    gLastAct[playerid] = act;
    // nothing to do for the job here: show the place button (shop doors, ...)
    if (act == ACT_NONE && !gCarrying[playerid]) { Places_Check(playerid); return; }
    Act_Set(playerid, gActKey[act]);
}

static Cargo_Freeze(playerid, ms, kind)
{
    gBusy[playerid] = true;
    TogglePlayerControllable(playerid, false);
    Cargo_SendAct(playerid, ACT_WAIT);
    SetTimerEx("Cargo_AnimDone", ms, false, "ii", playerid, kind);
}

static Cargo_MenuData(playerid)
{
    new msg[144];
    format(msg, sizeof msg, "#ARUI:cargo|tab=menu,work=%d,veh=%d,earned=%d,lic=%d,need=%d,loaded=%d,done=%d,shop=%d",
        gState[playerid] != CARGO_IDLE, gCar[playerid], gEarned[playerid], License_Has(playerid),
        gNeed[playerid], gLoaded[playerid], gDelivered[playerid], gState[playerid] >= CARGO_LOADING ? gShop[playerid] : -1);
    SendClientMessage(playerid, -1, msg);
}

static Cargo_NewOrders(playerid)
{
    for (new i = 0; i < CARGO_ORDERS; i++)
    {
        new s = random(sizeof gShops), boxes = CARGO_BOXES;     // always a full load: 4 below, 4 on top
        new Float:d = VectorSize(gShops[s][0] - CARGO_X, gShops[s][1] - CARGO_Y, 0.0);
        gOrder[playerid][i][0] = s;
        gOrder[playerid][i][1] = boxes;
        gOrder[playerid][i][2] = boxes * (30 + floatround(d / 45.0)) + 40;
    }
}

static Cargo_OrdersData(playerid)
{
    new msg[160], part[24];
    format(msg, sizeof msg, "#ARUI:cargo|tab=orders,work=%d,cur=%d,o=", gState[playerid] != CARGO_IDLE,
        gState[playerid] >= CARGO_LOADING ? gShop[playerid] : -1);
    for (new i = 0; i < CARGO_ORDERS; i++)
    {
        new s = gOrder[playerid][i][0];
        new Float:d = VectorSize(gShops[s][0] - CARGO_X, gShops[s][1] - CARGO_Y, 0.0);
        format(part, sizeof part, "%s%d:%d:%d:%d", i ? ";" : "", s, gOrder[playerid][i][1], gOrder[playerid][i][2], floatround(d));
        strcat(msg, part);
    }
    SendClientMessage(playerid, -1, msg);
}

// ---------------------------------------------------------------- flow

stock Cargo_Stop(playerid, bool:quiet)
{
    if (gState[playerid] == CARGO_IDLE) return;
    if (gTimer[playerid]) { KillTimer(gTimer[playerid]); gTimer[playerid] = 0; }
    if (gCarrying[playerid]) Cargo_ShowCarry(playerid, false);
    if (gBusy[playerid]) { gBusy[playerid] = false; TogglePlayerControllable(playerid, true); }
    Cargo_ClearBed(playerid);
    if (gTruck[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gTruck[playerid]);
        gTruck[playerid] = INVALID_VEHICLE_ID;
    }
    gState[playerid] = CARGO_IDLE;
    gLastAct[playerid] = -1;
    Cargo_SendAct(playerid, ACT_NONE);
    DisablePlayerCheckpoint(playerid);
    if (!quiet)
    {
        new msg[96];
        format(msg, sizeof msg, "أنهيت عمل النقل. ربحت اليوم $%d.", gEarned[playerid]);
        SendClientMessage(playerid, COLOR_YELLOW, msg);
    }
}

static Cargo_Start(playerid, car)
{
    if (gState[playerid] != CARGO_IDLE) return;
    if (!License_Has(playerid))
    {
        SendClientMessage(playerid, COLOR_RED, "تحتاج إلى رخصة قيادة للعمل سائقًا. توجّه إلى مركز التدريب.");
        return;
    }
    gCar[playerid] = car ? 1 : 0;
    gTruck[playerid] = CreateVehicle(gCargoCar[gCar[playerid]], TRUCK_X, TRUCK_Y, TRUCK_Z + 0.4, TRUCK_A, 1, 1, -1);
    if (gTruck[playerid] == INVALID_VEHICLE_ID)
    {
        SendClientMessage(playerid, COLOR_RED, "لا توجد سيارة متاحة الآن، حاول بعد قليل.");
        return;
    }
    Keys_SetOwner(gTruck[playerid], playerid);
    SetVehicleNumberPlate(gTruck[playerid], "CARGO");
    for (new i = 0; i < CARGO_BOXES; i++) gBoxObj[playerid][i] = INVALID_OBJECT_ID;
    gLoaded[playerid] = 0;
    gEarned[playerid] = 0;
    gNeed[playerid] = 0;
    gBusy[playerid] = false;
    gLastAct[playerid] = -1;
    gState[playerid] = CARGO_NOORDER;
    // load the CARRY animations now so the first lift is not skipped
    ApplyAnimation(playerid, "CARRY", "null", 4.1, false, false, false, false, 0);
    Cargo_NewOrders(playerid);
    gTimer[playerid] = SetTimerEx("Cargo_Tick", 250, true, "i", playerid);
    SendClientMessage(playerid, COLOR_GREEN, "سيارة العمل جاهزة. افتح الهاتف - طلبات الشحن واختر طلبًا.");
    Cargo_OrdersData(playerid);
}

static Cargo_Accept(playerid, idx)
{
    if (gState[playerid] != CARGO_NOORDER || idx < 0 || idx >= CARGO_ORDERS) return;
    gShop[playerid] = gOrder[playerid][idx][0];
    gNeed[playerid] = gOrder[playerid][idx][1];
    gPay[playerid] = gOrder[playerid][idx][2];
    gDelivered[playerid] = 0;
    gState[playerid] = CARGO_LOADING;
    SetPlayerCheckpoint(playerid, PALLET_X, PALLET_Y, PALLET_Z, 1.2);
    new msg[128];
    format(msg, sizeof msg, "قبلت الطلب: %d صناديق مقابل $%d. توجّه إلى المستودع وحمّل الصناديق في السيارة.", gNeed[playerid], gPay[playerid]);
    SendClientMessage(playerid, COLOR_BLUE, msg);
    SendClientMessage(playerid, -1, "#ARUI:close");
}

forward Cargo_AnimDone(playerid, kind);
public Cargo_AnimDone(playerid, kind)
{
    if (!IsPlayerConnected(playerid) || !gBusy[playerid]) return 0;
    gBusy[playerid] = false;
    TogglePlayerControllable(playerid, true);
    if (gState[playerid] == CARGO_IDLE) return 0;

    switch (kind)
    {
        case ACT_TAKE, ACT_UNLOAD:
        {
            Cargo_ShowCarry(playerid, true);
            if (kind == ACT_TAKE)
            {
                new Float:x, Float:y, Float:z;
                Cargo_Tailgate(playerid, x, y, z);
                SetPlayerCheckpoint(playerid, x, y, z, 1.2);
            }
            else
            {
                new s = gShop[playerid];
                SetPlayerCheckpoint(playerid, gShops[s][3], gShops[s][4], gShops[s][5], 1.2);
            }
        }
        case ACT_LOAD:
        {
            new slot = gLoaded[playerid], Float:x, Float:y, Float:z;
            Cargo_SlotPos(playerid, slot, x, y, z);
            gBoxObj[playerid][slot] = CreateObject(CARGO_BOX_MODEL, 0.0, 0.0, -50.0, 0.0, 0.0, 0.0);
            AttachObjectToVehicle(gBoxObj[playerid][slot], gTruck[playerid], x, y, z, 0.0, 0.0, (slot % 2) ? 3.0 : -2.0);
            gLoaded[playerid]++;
            if (gLoaded[playerid] >= gNeed[playerid])
            {
                gState[playerid] = CARGO_DRIVING;
                new s = gShop[playerid];
                SetPlayerCheckpoint(playerid, gShops[s][0], gShops[s][1], gShops[s][2], 5.0);
                SendClientMessage(playerid, COLOR_GREEN, "الحمولة جاهزة! اركب السيارة وتوجّه إلى المتجر (النقطة الحمراء).");
            }
            else
            {
                new msg[64];
                format(msg, sizeof msg, "حمّلت %d من أصل %d صناديق.", gLoaded[playerid], gNeed[playerid]);
                SendClientMessage(playerid, COLOR_WHITE, msg);
                SetPlayerCheckpoint(playerid, PALLET_X, PALLET_Y, PALLET_Z, 1.2);
            }
        }
        case ACT_DELIVER:
        {
            gDelivered[playerid]++;
            if (gLoaded[playerid] == 0)
            {
                GiveMoney(playerid, gPay[playerid]);
                gEarned[playerid] += gPay[playerid];
                new msg[112];
                format(msg, sizeof msg, "سلّمت الطلب كاملًا: +$%d. افتح الهاتف - طلبات الشحن لطلب جديد.", gPay[playerid]);
                SendClientMessage(playerid, COLOR_GREEN, msg);
                gState[playerid] = CARGO_NOORDER;
                gNeed[playerid] = 0;
                Cargo_NewOrders(playerid);
                DisablePlayerCheckpoint(playerid);
                SavePlayer(playerid);
            }
            else
            {
                new msg[64];
                format(msg, sizeof msg, "سلّمت صندوقًا (المتبقي %d).", gLoaded[playerid]);
                SendClientMessage(playerid, COLOR_WHITE, msg);
                new Float:x, Float:y, Float:z;
                Cargo_Tailgate(playerid, x, y, z);
                SetPlayerCheckpoint(playerid, x, y, z, 1.2);
            }
        }
    }
    return 1;
}

static Cargo_CurrentAct(playerid)
{
    if (gBusy[playerid]) return ACT_WAIT;
    new PLAYER_STATE:pstate = GetPlayerState(playerid);
    if (pstate != PLAYER_STATE_ONFOOT) return ACT_NONE;
    if (gState[playerid] == CARGO_IDLE || gState[playerid] == CARGO_NOORDER)
        return IsPlayerInRangeOfPoint(playerid, 2.5, CARGO_X, CARGO_Y, CARGO_Z) ? ACT_MENU : ACT_NONE;
    if (gTruck[playerid] == INVALID_VEHICLE_ID) return ACT_NONE;

    if (gState[playerid] == CARGO_LOADING)
    {
        if (!gCarrying[playerid] && gLoaded[playerid] < gNeed[playerid]
            && IsPlayerInRangeOfPoint(playerid, 1.8, PALLET_X, PALLET_Y, PALLET_Z)) return ACT_TAKE;
        if (gCarrying[playerid] && NearTailgate(playerid)) return ACT_LOAD;
    }
    else if (gState[playerid] == CARGO_UNLOADING)
    {
        new s = gShop[playerid];
        if (!gCarrying[playerid] && gLoaded[playerid] > 0 && NearTailgate(playerid)) return ACT_UNLOAD;
        if (gCarrying[playerid] && IsPlayerInRangeOfPoint(playerid, 2.0, gShops[s][3], gShops[s][4], gShops[s][5])) return ACT_DELIVER;
    }
    if (IsPlayerInRangeOfPoint(playerid, 2.5, CARGO_X, CARGO_Y, CARGO_Z)) return ACT_MENU;
    return ACT_NONE;
}

forward Cargo_Tick(playerid);
public Cargo_Tick(playerid)
{
    if (!IsPlayerConnected(playerid) || gState[playerid] == CARGO_IDLE) return 0;
    if (gCarrying[playerid] && !gBusy[playerid])
    {
        // never drive with a box in the hands, and keep the carry pose
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER || GetPlayerState(playerid) == PLAYER_STATE_PASSENGER)
        {
            RemovePlayerFromVehicle(playerid);
            SendClientMessage(playerid, COLOR_GREY, "ضع الصندوق أولًا قبل أن تركب.");
        }
        else if (GetPlayerSpecialAction(playerid) != SPECIAL_ACTION_CARRY)
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CARRY);
    }
    // the D-Max bed has a hard cover (its boot): open it while loading or
    // unloading, close it on the road
    if (gCar[playerid] == 0 && gTruck[playerid] != INVALID_VEHICLE_ID)
    {
        new bool:open = gState[playerid] == CARGO_LOADING || gState[playerid] == CARGO_UNLOADING;
        new bool:engine, bool:lights, bool:alarm, bool:doors, bool:bonnet, bool:boot, bool:objective;
        GetVehicleParamsEx(gTruck[playerid], engine, lights, alarm, doors, bonnet, boot, objective);
        if (boot != open) SetVehicleParamsEx(gTruck[playerid], engine, lights, alarm, doors, bonnet, open, objective);
    }
    Cargo_SendAct(playerid, Cargo_CurrentAct(playerid));
    return 1;
}

// the action button ("/act")
stock Cargo_Act(playerid)
{
    new act = Cargo_CurrentAct(playerid);
    if (act == ACT_NONE) return Places_Act(playerid);
    switch (act)
    {
        case ACT_MENU: Cargo_MenuData(playerid);
        case ACT_TAKE:
        {
            ApplyAnimation(playerid, "CARRY", "liftup", 4.1, false, false, false, false, 0, SYNC_ALL);
            Cargo_Freeze(playerid, CARGO_LIFT_MS, ACT_TAKE);
        }
        case ACT_LOAD:
        {
            Cargo_ShowCarry(playerid, false);
            ApplyAnimation(playerid, "CARRY", "putdwn", 4.1, false, false, false, false, 0, SYNC_ALL);
            Cargo_Freeze(playerid, CARGO_PUT_MS, ACT_LOAD);
        }
        case ACT_UNLOAD:
        {
            gLoaded[playerid]--;
            new slot = gLoaded[playerid];
            if (gBoxObj[playerid][slot] != INVALID_OBJECT_ID) { DestroyObject(gBoxObj[playerid][slot]); gBoxObj[playerid][slot] = INVALID_OBJECT_ID; }
            ApplyAnimation(playerid, "CARRY", "liftup", 4.1, false, false, false, false, 0, SYNC_ALL);
            Cargo_Freeze(playerid, CARGO_LIFT_MS, ACT_UNLOAD);
        }
        case ACT_DELIVER:
        {
            Cargo_ShowCarry(playerid, false);
            ApplyAnimation(playerid, "CARRY", "putdwn", 4.1, false, false, false, false, 0, SYNC_ALL);
            Cargo_Freeze(playerid, CARGO_PUT_MS, ACT_DELIVER);
        }
    }
    return 1;
}

// called every 700 ms for players not in the job, so the warehouse button shows
stock Cargo_IdleCheck(playerid)
{
    if (gState[playerid] != CARGO_IDLE) return;
    // a dialog is open: the big button would cover it
    if (GetPlayerDialogID(playerid) != INVALID_DIALOG_ID) { gLastAct[playerid] = ACT_NONE; Act_Set(playerid, ""); return; }
    new act = (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT
        && IsPlayerInRangeOfPoint(playerid, 2.5, CARGO_X, CARGO_Y, CARGO_Z)) ? ACT_MENU : ACT_NONE;
    if (act == ACT_NONE) { gLastAct[playerid] = ACT_NONE; Places_Check(playerid); return; }
    Cargo_SendAct(playerid, act);
}

// called from OnPlayerEnterCheckpoint; returns 1 when the checkpoint was ours
stock Cargo_OnCheckpoint(playerid)
{
    if (gState[playerid] == CARGO_DRIVING)
    {
        if (GetPlayerVehicleID(playerid) != gTruck[playerid]) return 1;
        gState[playerid] = CARGO_UNLOADING;
        new Float:x, Float:y, Float:z;
        Cargo_Tailgate(playerid, x, y, z);
        SetPlayerCheckpoint(playerid, x, y, z, 1.2);
        SendClientMessage(playerid, COLOR_BLUE, "وصلت إلى المتجر. انزل وأنزِل الصناديق من خلف السيارة وأدخلها إلى المتجر.");
        return 1;
    }
    return gState[playerid] != CARGO_IDLE;
}

stock Cargo_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/act", true)) return Cargo_Act(playerid);
    if (strcmp(cmd, "/cargo", true)) return 0;

    new sub[12], arg = -1;
    new p = 0;
    while (params[p] == ' ') p++;
    new q = 0;
    while (params[p] && params[p] != ' ' && q < sizeof sub - 1) sub[q++] = params[p++];
    sub[q] = '\0';
    while (params[p] == ' ') p++;
    if (params[p]) arg = strval(params[p]);

    if (!strcmp(sub, "start"))
    {
        if (!IsPlayerInRangeOfPoint(playerid, 6.0, CARGO_X, CARGO_Y, CARGO_Z))
            return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون في مستودع البضائع."), 1;
        Cargo_Start(playerid, arg);
        return 1;
    }
    if (!strcmp(sub, "stop")) { SendClientMessage(playerid, -1, "#ARUI:close"); Cargo_Stop(playerid, false); return 1; }
    if (!strcmp(sub, "accept")) { Cargo_Accept(playerid, arg); return 1; }
    if (!strcmp(sub, "app"))
    {
        if (gState[playerid] == CARGO_IDLE)
        {
            SetPlayerCheckpoint(playerid, CARGO_X, CARGO_Y, CARGO_Z, 2.0);
            SendClientMessage(playerid, COLOR_GREY, "الطلبات متاحة لعمال نقل البضائع فقط. توجّه إلى المستودع (النقطة الحمراء).");
            return 1;
        }
        Cargo_OrdersData(playerid);
        return 1;
    }
    if (!strcmp(sub, "menu"))
    {
        if (gState[playerid] == CARGO_IDLE && !IsPlayerInRangeOfPoint(playerid, 6.0, CARGO_X, CARGO_Y, CARGO_Z))
        {
            SetPlayerCheckpoint(playerid, CARGO_X, CARGO_Y, CARGO_Z, 2.0);
            return SendClientMessage(playerid, COLOR_GREY, "توجّه إلى مستودع البضائع (النقطة الحمراء)."), 1;
        }
        Cargo_MenuData(playerid);
        return 1;
    }
    // "/cargo" alone: same as the menu, or show the way to the warehouse
    if (gState[playerid] != CARGO_IDLE || IsPlayerInRangeOfPoint(playerid, 6.0, CARGO_X, CARGO_Y, CARGO_Z))
        Cargo_MenuData(playerid);
    else
    {
        SetPlayerCheckpoint(playerid, CARGO_X, CARGO_Y, CARGO_Z, 2.0);
        SendClientMessage(playerid, COLOR_GREY, "توجّه إلى مستودع البضائع (النقطة الحمراء).");
    }
    return 1;
}

stock Cargo_OnDisconnect(playerid)
{
    Cargo_Stop(playerid, true);
    gLastAct[playerid] = -1;
}
