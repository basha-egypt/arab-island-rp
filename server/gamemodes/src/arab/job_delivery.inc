/*
    Arab Island RP - delivery job (Ocean Docks).
    Copy this file to add another job: change the ids, depot, vehicle model,
    route table and pay, then include it in arab_rp.pwn.
*/

#if defined _arab_job_delivery_included
    #endinput
#endif
#define _arab_job_delivery_included

#define DEPOT_X             -1203.5
#define DEPOT_Y             1203.5
#define DEPOT_Z             16.7
#define DELIVERY_VEHICLE    482      // Toyota Hiace mod
#define DELIVERY_PAY_MIN    250
#define DELIVERY_PAY_RAND   201

// one van per working player, created by /work and removed when the shift ends
// (parked vans crowded the cargo yard)
static gDeliveryVan[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };

// drop-off points inside Los Santos
static const Float:gDeliveryPoints[][3] =
{
    {-148.1, 719.9, 8.9},       // capital
    {-783.2, 1049.4, 22.3},     // economic housing 1 (moved off a v9 building)
    {-1563.8, 212.7, 24.1},     // middle housing 1
    {-2104.3, 482.9, 22.4},     // coast
    {-1463.7, 583.0, 18.6},     // gas station 1
    {-105.8, 906.9, 7.0},       // capital parking
    {-82.6, 1478.7, 7.3},       // gas station 3
    {-568.0, 2089.2, 4.0}       // delta village
};

stock bool:IsDeliveryVehicle(vehicleid)
{
    if (vehicleid == INVALID_VEHICLE_ID || vehicleid == 0) return false;
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gDeliveryVan[i] == vehicleid) return true;
    }
    return false;
}

stock Delivery_DestroyVan(playerid)
{
    if (gDeliveryVan[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gDeliveryVan[playerid]);
        gDeliveryVan[playerid] = INVALID_VEHICLE_ID;
    }
}

stock Delivery_Init()
{
    CreatePickup(1239, 1, DEPOT_X, DEPOT_Y, DEPOT_Z, -1);
    Create3DTextLabel("وظيفة التوصيل\nاقترب واضغط الزر", COLOR_YELLOW, DEPOT_X, DEPOT_Y, DEPOT_Z + 0.6, 15.0, 0);
}

stock Delivery_Next(playerid)
{
    new next;
    do
    {
        next = random(sizeof gDeliveryPoints);
    }
    while (next == Player[playerid][pRoute] && sizeof gDeliveryPoints > 1);

    Player[playerid][pRoute] = next;
    SetPlayerCheckpoint(playerid, gDeliveryPoints[next][0], gDeliveryPoints[next][1], gDeliveryPoints[next][2], 5.0);
}

stock Delivery_Stop(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    Delivery_DestroyVan(playerid);
    Player[playerid][pWorking] = false;
    if (IsPlayerConnected(playerid)) DisablePlayerCheckpoint(playerid);
}

stock Delivery_OnCheckpoint(playerid)
{
    if (!Player[playerid][pWorking]) return 0;

    if (!IsDeliveryVehicle(GetPlayerVehicleID(playerid)) || GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        SendClientMessage(playerid, COLOR_RED, "يجب أن تقود شاحنة التوصيل.");
        return 1;
    }

    new pay = DELIVERY_PAY_MIN + random(DELIVERY_PAY_RAND);
    GiveMoney(playerid, pay);
    Player[playerid][pDeliveries]++;

    new msg[128];
    format(msg, sizeof msg, "تم التوصيل! ربحت $%d. مجموع توصيلاتك: %d", pay, Player[playerid][pDeliveries]);
    SendClientMessage(playerid, COLOR_GREEN, msg);

    SavePlayer(playerid);
    Delivery_Next(playerid);
    return 1;
}

stock Delivery_OnCommand(playerid, const cmd[])
{
    if (!strcmp(cmd, "/job", true))
    {
        if (!IsPlayerInRangeOfPoint(playerid, 3.0, DEPOT_X, DEPOT_Y, DEPOT_Z))
        {
            SetPlayerCheckpoint(playerid, DEPOT_X, DEPOT_Y, DEPOT_Z, 3.0);
            return SendClientMessage(playerid, COLOR_GREY, "توجّه إلى مقر التوصيل (المعلّم بالأحمر في الخريطة) واكتب /job."), 1;
        }
        if (Player[playerid][pJob] == JOB_DELIVERY)
            return SendClientMessage(playerid, COLOR_GREY, "أنت سائق توصيل بالفعل."), 1;

        Player[playerid][pJob] = JOB_DELIVERY;
        DisablePlayerCheckpoint(playerid);
        SendClientMessage(playerid, COLOR_GREEN, "أصبحت سائق توصيل! اكتب /work لاستلام شاحنتك.");
        SavePlayer(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/quitjob", true))
    {
        if (Player[playerid][pJob] == JOB_NONE) return SendClientMessage(playerid, COLOR_GREY, "ليست لديك وظيفة."), 1;
        Player[playerid][pJob] = JOB_NONE;
        Delivery_Stop(playerid);
        SendClientMessage(playerid, COLOR_YELLOW, "استقلت من وظيفتك.");
        SavePlayer(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/work", true))
    {
        if (!License_Has(playerid))
            return SendClientMessage(playerid, COLOR_RED, "تحتاج إلى رخصة قيادة للعمل سائقًا. توجّه إلى مركز التدريب (/license)."), 1;
        if (Player[playerid][pJob] != JOB_DELIVERY)
            return SendClientMessage(playerid, COLOR_GREY, "لست سائق توصيل. توجّه إلى المقر واكتب /job."), 1;
        if (Player[playerid][pWorking])
            return SendClientMessage(playerid, COLOR_GREY, "أنت تعمل بالفعل، اتبع النقطة الحمراء."), 1;
        if (!IsPlayerInRangeOfPoint(playerid, 30.0, DEPOT_X, DEPOT_Y, DEPOT_Z))
        {
            SetPlayerCheckpoint(playerid, DEPOT_X, DEPOT_Y, DEPOT_Z, 3.0);
            return SendClientMessage(playerid, COLOR_GREY, "توجّه إلى مقر التوصيل واكتب /work لاستلام شاحنتك."), 1;
        }
        Delivery_DestroyVan(playerid);
        gDeliveryVan[playerid] = CreateVehicle(DELIVERY_VEHICLE, DEPOT_X + 6.0, DEPOT_Y + 8.0, DEPOT_Z + 0.5, 0.0, 1, 1, -1);
        if (gDeliveryVan[playerid] == INVALID_VEHICLE_ID)
            return SendClientMessage(playerid, COLOR_RED, "لا توجد شاحنة متاحة الآن، حاول بعد قليل."), 1;
        Keys_SetOwner(gDeliveryVan[playerid], playerid);
        PutPlayerInVehicle(playerid, gDeliveryVan[playerid], 0);

        Player[playerid][pWorking] = true;
        Player[playerid][pRoute] = -1;
        Delivery_Next(playerid);
        SendClientMessage(playerid, COLOR_GREEN, "بدأت العمل! توجّه إلى النقطة الحمراء لتوصيل البضاعة.");
        return 1;
    }

    if (!strcmp(cmd, "/stopwork", true))
    {
        if (!Player[playerid][pWorking]) return SendClientMessage(playerid, COLOR_GREY, "أنت لا تعمل الآن."), 1;
        Delivery_Stop(playerid);
        SendClientMessage(playerid, COLOR_YELLOW, "أوقفت العمل.");
        return 1;
    }
    return 0;
}

#define DIALOG_DELIVERY     131

// the depot button: one menu instead of /job, /work, /stopwork, /quitjob
stock Delivery_Menu(playerid)
{
    new list[256];
    if (Player[playerid][pJob] != JOB_DELIVERY) list = "الانضمام إلى وظيفة التوصيل";
    else if (!Player[playerid][pWorking]) list = "بدء العمل واستلام الشاحنة\nالاستقالة من الوظيفة";
    else list = "إنهاء العمل وإرجاع الشاحنة\nالاستقالة من الوظيفة";
    ShowPlayerDialog(playerid, DIALOG_DELIVERY, DIALOG_STYLE_LIST, "وظيفة التوصيل (من 250$ إلى 450$ لكل توصيلة)", list, "اختيار", "إغلاق");
}

stock Delivery_OnDialog(playerid, dialogid, response, listitem)
{
    if (dialogid != DIALOG_DELIVERY) return 0;
    if (!response) return 1;
    if (Player[playerid][pJob] != JOB_DELIVERY) return Delivery_OnCommand(playerid, "/job"), 1;
    if (listitem == 1) return Delivery_OnCommand(playerid, "/quitjob"), 1;
    if (Player[playerid][pWorking]) return Delivery_OnCommand(playerid, "/stopwork"), 1;
    return Delivery_OnCommand(playerid, "/work"), 1;
}
