/*
    Arab Island RP - delivery job (Ocean Docks).
    Copy this file to add another job: change the ids, depot, vehicle model,
    route table and pay, then include it in arab_rp.pwn.
*/

#if defined _arab_job_delivery_included
    #endinput
#endif
#define _arab_job_delivery_included

#define DEPOT_X             2195.0
#define DEPOT_Y             -2265.0
#define DEPOT_Z             13.55
#define DELIVERY_VEHICLE    414      // Mule
#define DELIVERY_PAY_MIN    250
#define DELIVERY_PAY_RAND   201

new gDeliveryVehicles[4];

// drop-off points inside Los Santos
static const Float:gDeliveryPoints[][3] =
{
    {2495.0, -1687.0, 13.52},   // Grove Street
    {2105.0, -1806.0, 13.55},   // Idlewood
    {1479.0, -1745.0, 13.55},   // Pershing Square
    {1130.0, -1440.0, 15.80},   // Verona Mall
    {2225.0, -1160.0, 25.70},   // Jefferson
    {1365.0, -1280.0, 13.55},   // Market
    {1830.0, -1680.0, 13.55},   // Alhambra
    {2410.0, -1490.0, 23.83}    // East Los Santos
};

stock bool:IsDeliveryVehicle(vehicleid)
{
    for (new i = 0; i < sizeof gDeliveryVehicles; i++)
    {
        if (gDeliveryVehicles[i] == vehicleid) return true;
    }
    return false;
}

stock Delivery_Init()
{
    CreatePickup(1239, 1, DEPOT_X, DEPOT_Y, DEPOT_Z, -1);
    Create3DTextLabel("Delivery Job\n/job", COLOR_YELLOW, DEPOT_X, DEPOT_Y, DEPOT_Z + 0.6, 15.0, 0);
    for (new i = 0; i < sizeof gDeliveryVehicles; i++)
    {
        gDeliveryVehicles[i] = CreateVehicle(DELIVERY_VEHICLE, DEPOT_X + 6.0 + (i * 4.5), DEPOT_Y + 8.0, DEPOT_Z + 0.5, 0.0, 1, 1, 300);
    }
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
    if (!IsValidPlayer(playerid)) return;
    Player[playerid][pWorking] = false;
    DisablePlayerCheckpoint(playerid);
}

stock Delivery_OnCheckpoint(playerid)
{
    if (!Player[playerid][pWorking]) return 0;

    if (!IsDeliveryVehicle(GetPlayerVehicleID(playerid)) || GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        SendClientMessage(playerid, COLOR_RED, "لازم تكون سايق شاحنة التوصيل.");
        return 1;
    }

    new pay = DELIVERY_PAY_MIN + random(DELIVERY_PAY_RAND);
    GiveMoney(playerid, pay);
    Player[playerid][pDeliveries]++;

    new msg[128];
    format(msg, sizeof msg, "تم التوصيل! كسبت $%d. مجموع توصيلاتك: %d", pay, Player[playerid][pDeliveries]);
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
            return SendClientMessage(playerid, COLOR_GREY, "روح لمقر التوصيل (معلّم بالأحمر في الخريطة) واكتب /job."), 1;
        }
        if (Player[playerid][pJob] == JOB_DELIVERY)
            return SendClientMessage(playerid, COLOR_GREY, "أنت أصلاً سائق توصيل."), 1;

        Player[playerid][pJob] = JOB_DELIVERY;
        DisablePlayerCheckpoint(playerid);
        SendClientMessage(playerid, COLOR_GREEN, "صرت سائق توصيل! اركب شاحنة واكتب /work.");
        SavePlayer(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/quitjob", true))
    {
        if (Player[playerid][pJob] == JOB_NONE) return SendClientMessage(playerid, COLOR_GREY, "ما عندك وظيفة."), 1;
        Player[playerid][pJob] = JOB_NONE;
        Delivery_Stop(playerid);
        SendClientMessage(playerid, COLOR_YELLOW, "استقلت من وظيفتك.");
        SavePlayer(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/work", true))
    {
        if (Player[playerid][pJob] != JOB_DELIVERY)
            return SendClientMessage(playerid, COLOR_GREY, "أنت مو سائق توصيل. روح للمقر واكتب /job."), 1;
        if (!IsDeliveryVehicle(GetPlayerVehicleID(playerid)) || GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
            return SendClientMessage(playerid, COLOR_GREY, "لازم تسوق شاحنة من مقر التوصيل."), 1;
        if (Player[playerid][pWorking])
            return SendClientMessage(playerid, COLOR_GREY, "أنت شغال أصلاً، اتبع النقطة الحمراء."), 1;

        Player[playerid][pWorking] = true;
        Player[playerid][pRoute] = -1;
        Delivery_Next(playerid);
        SendClientMessage(playerid, COLOR_GREEN, "بدأت الشغل! روح للنقطة الحمراء عشان توصل البضاعة.");
        return 1;
    }

    if (!strcmp(cmd, "/stopwork", true))
    {
        if (!Player[playerid][pWorking]) return SendClientMessage(playerid, COLOR_GREY, "أنت مو شغال."), 1;
        Delivery_Stop(playerid);
        SendClientMessage(playerid, COLOR_YELLOW, "وقفت الشغل.");
        return 1;
    }
    return 0;
}
