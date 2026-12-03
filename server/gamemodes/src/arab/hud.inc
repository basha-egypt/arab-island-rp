/*
    Arab Island RP - phone HUD link + in-game menu commands.

    Needs (hunger / thirst / sleep, 0-100) live on the server, drop over time,
    are saved in the "needs" table, and are pushed to the Arab Island client as
    a hidden message "#ARHUD:<hunger>,<thirst>,<sleep>" (the client updates the
    HUD bars and never shows it in chat).

    Commands used by the HUD buttons and the radial menu:
      /mv      vehicle menu (engine, lights, lock, bonnet, boot)
      /gps     places in the city -> checkpoint
      /loc     share your location with people near you
      /report  message the admins
      /anim    animations, /stopanim
      /id      your ID card
      /props /vip   coming soon
    Needs:  /eat  /drink  /sleep
*/

#if defined _arab_hud_included
    #endinput
#endif
#define _arab_hud_included

#define DIALOG_GPS          110
#define DIALOG_REPORT       111
#define DIALOG_ANIM         112
#define DIALOG_ID           113
#define DIALOG_MV           114

#define NEED_MAX            100
#define EAT_PRICE           40
#define DRINK_PRICE         15

static gHunger[MAX_PLAYERS], gThirst[MAX_PLAYERS], gSleep[MAX_PLAYERS];
static bool:gNeedsLoaded[MAX_PLAYERS], bool:gSleeping[MAX_PLAYERS], bool:gGpsActive[MAX_PLAYERS];
static gNeedsTick;

static const Float:gGpsPlaces[][3] = {
    { 1742.9, -1861.6, 13.58 },     // Unity station (spawn)
    { DEALER_X, DEALER_Y, DEALER_Z },  // car dealership (dealer.inc)
    { 1481.0, -1771.0, 18.80 },     // driving school (license.inc)
    { 2181.0, -2265.0, 13.55 },     // cargo warehouse (job_cargo.inc)
    { 1172.0, -1323.0, 15.40 },     // All Saints hospital
    { 1555.0, -1675.0, 16.20 },     // LSPD
    { 1481.0, -1772.0, 18.80 },     // City Hall
    { DEPOT_X, DEPOT_Y, DEPOT_Z },  // delivery depot
    { 2074.0, -1831.0, 13.55 },     // Pay 'n' Spray
    { 2495.0, -1687.0, 13.50 }      // Grove Street
};
static const gGpsNames[][] = {
    "محطة يونيتي (نقطة البداية)",
    "معرض السيارات",
    "مركز تدريب القيادة",
    "مستودع نقل البضائع",
    "المستشفى",
    "مركز الشرطة",
    "البلدية",
    "مقر وظيفة التوصيل",
    "ورشة الرش",
    "حي جروف ستريت"
};

// index 0 = stop animation (handled in the dialog), index 1 = military salute (mods/anims/hormat.ifp)
static const gAnimLib[][] = { "", "HORMAT", "PED", "PED", "BEACH", "CRACK", "GANGS", "DEALER", "ON_LOOKERS", "PED" };
static const gAnimName[][] = { "", "HormatSam", "SEAT_IDLE", "IDLE_CHAT", "PARKSIT_M_LOOP", "CRCKIDLE2", "PRTIAL_GNGTLKA", "DEALER_IDLE", "WAVE_LOOP", "XPRESSSCRATCH" };
static const gAnimLabel[][] = { "{FF5E7A}إيقاف الحركة", "تحية عسكرية", "جلوس", "دردشة", "جلوس على الأرض", "استلقاء", "حديث بالإشارة", "وقفة انتظار", "تأشير", "حك الرأس" };

// ------------------------------------------------------------------

stock Hud_Init()
{
    DBExec("CREATE TABLE IF NOT EXISTS needs (id INTEGER PRIMARY KEY, hunger INTEGER DEFAULT 100, thirst INTEGER DEFAULT 100, sleep INTEGER DEFAULT 100)");
    SetTimer("Hud_NeedsTimer", 60000, true);
}

static ClampNeed(value)
{
    if (value < 0) return 0;
    if (value > NEED_MAX) return NEED_MAX;
    return value;
}

stock Hud_Sync(playerid)
{
    if (!IsLogged(playerid)) return;
    new msg[32];
    format(msg, sizeof msg, "#ARHUD:%d,%d,%d", gHunger[playerid], gThirst[playerid], gSleep[playerid]);
    SendClientMessage(playerid, -1, msg);
}

static Hud_LoadNeeds(playerid)
{
    gHunger[playerid] = NEED_MAX; gThirst[playerid] = NEED_MAX; gSleep[playerid] = NEED_MAX;

    new query[96];
    format(query, sizeof query, "SELECT hunger, thirst, sleep FROM needs WHERE id=%d", Player[playerid][pID]);
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r != DBResult:0)
    {
        if (DB_GetRowCount(r) > 0)
        {
            gHunger[playerid] = ClampNeed(DB_GetFieldInt(r, 0));
            gThirst[playerid] = ClampNeed(DB_GetFieldInt(r, 1));
            gSleep[playerid] = ClampNeed(DB_GetFieldInt(r, 2));
        }
        DB_FreeResultSet(r);
    }
    gNeedsLoaded[playerid] = true;
}

stock Hud_SaveNeeds(playerid)
{
    if (!gNeedsLoaded[playerid] || !IsLogged(playerid)) return;
    new query[160];
    format(query, sizeof query, "INSERT OR REPLACE INTO needs (id, hunger, thirst, sleep) VALUES (%d, %d, %d, %d)",
        Player[playerid][pID], gHunger[playerid], gThirst[playerid], gSleep[playerid]);
    DBExec(query);
}

// The client waits only a few ms for an animation block, so the first
// ApplyAnimation of a library can be dropped. Touch every library on spawn.
static PreloadAnimLibs(playerid)
{
    static const libs[][] = { "HORMAT", "BEACH", "CRACK", "GANGS", "DEALER", "ON_LOOKERS", "FOOD", "BAR" };
    for (new i = 0; i < sizeof libs; i++) ApplyAnimation(playerid, libs[i], "null", 0.0, false, false, false, false, 0);
    return 1;
}

stock Hud_OnSpawn(playerid)
{
    PreloadAnimLibs(playerid);
    if (!gNeedsLoaded[playerid]) Hud_LoadNeeds(playerid);
    Hud_Sync(playerid);
}

// which: 0 = hunger, 1 = thirst, 2 = sleep (used by inventory.inc)
stock Hud_AddNeed(playerid, which, amount)
{
    if (which == 0) gHunger[playerid] = ClampNeed(gHunger[playerid] + amount);
    else if (which == 1) gThirst[playerid] = ClampNeed(gThirst[playerid] + amount);
    else gSleep[playerid] = ClampNeed(gSleep[playerid] + amount);
    Hud_Sync(playerid);
}

stock Hud_OnDisconnect(playerid)
{
    Hud_SaveNeeds(playerid);
    gNeedsLoaded[playerid] = false;
    gSleeping[playerid] = false;
    gGpsActive[playerid] = false;
}

forward Hud_NeedsTimer();
public Hud_NeedsTimer()
{
    gNeedsTick++;
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i) || !gNeedsLoaded[i]) continue;

        if (gSleeping[i])
        {
            gSleep[i] = ClampNeed(gSleep[i] + 20);
            if (gSleep[i] >= NEED_MAX) Hud_WakeUp(i, true);
        }
        else if (gNeedsTick % 4 == 0)
        {
            gSleep[i] = ClampNeed(gSleep[i] - 1);
        }
        if (gNeedsTick % 3 == 0) gHunger[i] = ClampNeed(gHunger[i] - 1);
        if (gNeedsTick % 2 == 0) gThirst[i] = ClampNeed(gThirst[i] - 1);

        if (gHunger[i] == 0 || gThirst[i] == 0)
        {
            new Float:hp;
            GetPlayerHealth(i, hp);
            if (hp > 10.0) SetPlayerHealth(i, hp - 5.0);
            SendClientMessage(i, COLOR_RED, gHunger[i] == 0 ? "أنت جائع! اكتب /eat" : "أنت عطشان! اكتب /drink");
        }
        Hud_Sync(i);
        if (gNeedsTick % 5 == 0) Hud_SaveNeeds(i);
    }
    return 1;
}

static Hud_WakeUp(playerid, bool:rested)
{
    gSleeping[playerid] = false;
    TogglePlayerControllable(playerid, true);
    ClearAnimations(playerid, SYNC_ALL);
    SendClientMessage(playerid, COLOR_GREEN, rested ? "استيقظت وأنت مرتاح." : "استيقظت من النوم.");
    return 1;
}

// ------------------------------------------------------------------

static ShowGps(playerid)
{
    new list[512];
    for (new i = 0; i < sizeof gGpsNames; i++)
    {
        strcat(list, gGpsNames[i]);
        strcat(list, "\n");
    }
    ShowPlayerDialog(playerid, DIALOG_GPS, DIALOG_STYLE_LIST, "الخريطة - إلى أين تريد الذهاب؟", list, "تحديد", "إغلاق");
    return 1;
}

static ShowAnims(playerid)
{
    new list[384];
    for (new i = 0; i < sizeof gAnimLabel; i++)
    {
        strcat(list, gAnimLabel[i]);
        strcat(list, "\n");
    }
    ShowPlayerDialog(playerid, DIALOG_ANIM, DIALOG_STYLE_LIST, "الحركات (/stopanim للإيقاف)", list, "تنفيذ", "إغلاق");
    return 1;
}

static ShowVehicleMenu(playerid)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
        return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون سائق السيارة.");
    ShowPlayerDialog(playerid, DIALOG_MV, DIALOG_STYLE_LIST, "قائمة السيارة",
        "تشغيل / إطفاء المحرك\nالأنوار\nقفل / فتح الأبواب\nفتح / إغلاق غطاء المحرك\nفتح / إغلاق صندوق السيارة",
        "تنفيذ", "إغلاق");
    return 1;
}

static ToggleVehicleParam(vehicleid, which)
{
    new engine, lights, alarm, doors, bonnet, boot, objective;
    GetVehicleParamsEx(vehicleid, engine, lights, alarm, doors, bonnet, boot, objective);
    switch (which)
    {
        case 0: engine = (engine == 1) ? 0 : 1;
        case 1: lights = (lights == 1) ? 0 : 1;
        case 2: doors = (doors == 1) ? 0 : 1;
        case 3: bonnet = (bonnet == 1) ? 0 : 1;
        case 4: boot = (boot == 1) ? 0 : 1;
    }
    SetVehicleParamsEx(vehicleid, engine, lights, alarm, doors, bonnet, boot, objective);
}

// ------------------------------------------------------------------

stock Hud_OnCommand(playerid, const cmd[], const params[])
{
    #pragma unused params
    new msg[144];

    if (!strcmp(cmd, "/mv", true)) return ShowVehicleMenu(playerid), 1;
    if (!strcmp(cmd, "/gps", true)) return ShowGps(playerid), 1;
    if (!strcmp(cmd, "/anim", true)) return ShowAnims(playerid), 1;

    if (!strcmp(cmd, "/salute", true))
    {
        if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 1;
        ApplyAnimation(playerid, "HORMAT", "HormatSam", 4.0, true, false, false, false, 0, SYNC_ALL);
        return 1;
    }

    if (!strcmp(cmd, "/stopanim", true))
    {
        if (gSleeping[playerid]) Hud_WakeUp(playerid, false);
        else ClearAnimations(playerid, SYNC_ALL);
        return 1;
    }

    if (!strcmp(cmd, "/loc", true))
    {
        new Float:x, Float:y, Float:z;
        GetPlayerPos(playerid, x, y, z);
        format(msg, sizeof msg, "* %s يرسل موقعه: (%d, %d)", GetRPName(playerid), floatround(x), floatround(y));
        ProxMessage(playerid, CHAT_RANGE * 2.0, COLOR_ME, msg);
        return 1;
    }

    if (!strcmp(cmd, "/report", true))
    {
        ShowPlayerDialog(playerid, DIALOG_REPORT, DIALOG_STYLE_INPUT, "الدعم",
            "اكتب مشكلتك أو بلاغك وسيصل إلى المشرفين:", "إرسال", "إلغاء");
        return 1;
    }

    if (!strcmp(cmd, "/id", true))
    {
        new body[256];
        format(body, sizeof body,
            "الاسم: %s\nرقم الحساب: %d\nالوظيفة: %s\nالمال: $%d\n\nالجوع: %d%%   العطش: %d%%   النوم: %d%%",
            GetRPName(playerid), Player[playerid][pID],
            Player[playerid][pJob] == JOB_DELIVERY ? "توصيل" : "بدون وظيفة",
            Player[playerid][pMoney], gHunger[playerid], gThirst[playerid], gSleep[playerid]);
        ShowPlayerDialog(playerid, DIALOG_ID, DIALOG_STYLE_MSGBOX, "الهوية", body, "حسنًا", "");
        return 1;
    }

    if (!strcmp(cmd, "/props", true) || !strcmp(cmd, "/vip", true))
        return SendClientMessage(playerid, COLOR_BLUE, "هذا القسم قادم قريبًا بإذن الله."), 1;

    if (!strcmp(cmd, "/eat", true))
    {
        if (Player[playerid][pMoney] < EAT_PRICE)
            return SendClientMessage(playerid, COLOR_GREY, "لا تملك مالًا كافيًا للطعام ($40)."), 1;
        GiveMoney(playerid, -EAT_PRICE);
        gHunger[playerid] = ClampNeed(gHunger[playerid] + 35);
        ApplyAnimation(playerid, "FOOD", "EAT_Burger", 4.1, false, false, false, false, 0, SYNC_ALL);
        format(msg, sizeof msg, "* %s يأكل.", GetRPName(playerid));
        ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
        Hud_Sync(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/drink", true))
    {
        if (Player[playerid][pMoney] < DRINK_PRICE)
            return SendClientMessage(playerid, COLOR_GREY, "لا تملك مالًا كافيًا للشراب ($15)."), 1;
        GiveMoney(playerid, -DRINK_PRICE);
        gThirst[playerid] = ClampNeed(gThirst[playerid] + 40);
        ApplyAnimation(playerid, "BAR", "dnk_stndM_loop", 4.1, false, false, false, false, 0, SYNC_ALL);
        format(msg, sizeof msg, "* %s يشرب.", GetRPName(playerid));
        ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
        Hud_Sync(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/sleep", true))
    {
        if (gSleeping[playerid]) return Hud_WakeUp(playerid, false), 1;
        if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
            return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون واقفًا على الأرض."), 1;
        gSleeping[playerid] = true;
        TogglePlayerControllable(playerid, false);
        ApplyAnimation(playerid, "CRACK", "crckidle2", 4.1, true, false, false, false, 0, SYNC_ALL);
        SendClientMessage(playerid, COLOR_BLUE, "نمت. يزداد النوم كل دقيقة، اكتب /sleep مرة أخرى لتستيقظ.");
        return 1;
    }
    return 0;
}

// returns 1 if the dialog belonged to this module
stock Hud_OnDialog(playerid, dialogid, response, listitem, const inputtext[])
{
    if (dialogid == DIALOG_GPS)
    {
        if (!response) return 1;
        if (listitem < 0 || listitem >= sizeof gGpsPlaces) return 1;
        if (Player[playerid][pWorking])
            return SendClientMessage(playerid, COLOR_GREY, "أنهِ عمل التوصيل أولًا (/stopwork)."), 1;
        SetPlayerCheckpoint(playerid, gGpsPlaces[listitem][0], gGpsPlaces[listitem][1], gGpsPlaces[listitem][2], 4.0);
        gGpsActive[playerid] = true;
        new msg[96];
        format(msg, sizeof msg, "وُضعت علامة على: %s", gGpsNames[listitem]);
        SendClientMessage(playerid, COLOR_GREEN, msg);
        return 1;
    }

    if (dialogid == DIALOG_ANIM)
    {
        if (!response || listitem < 0 || listitem >= sizeof gAnimName) return 1;
        if (listitem == 0)
        {
            if (gSleeping[playerid]) Hud_WakeUp(playerid, false);
            else ClearAnimations(playerid, SYNC_ALL);
            return 1;
        }
        if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 1;
        ApplyAnimation(playerid, gAnimLib[listitem], gAnimName[listitem], 4.1, true, false, false, false, 0, SYNC_ALL);
        return 1;
    }

    if (dialogid == DIALOG_MV)
    {
        if (!response || listitem < 0 || listitem > 4) return 1;
        if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER) return 1;
        if (listitem == 2) return Keys_ToggleLock(playerid), 1;
        ToggleVehicleParam(GetPlayerVehicleID(playerid), listitem);
        return 1;
    }

    if (dialogid == DIALOG_REPORT)
    {
        if (!response || inputtext[0] == '\0') return 1;
        new msg[144];
        format(msg, sizeof msg, "[بلاغ] %s (%d): %.90s", GetRPName(playerid), playerid, inputtext);
        SendAdminMessage(COLOR_RED, msg);
        SendClientMessage(playerid, COLOR_GREEN, "وصل بلاغك إلى المشرفين، شكرًا لك.");
        return 1;
    }

    if (dialogid == DIALOG_ID) return 1;
    return 0;
}

// returns 1 if the checkpoint was a GPS mark
stock Hud_OnCheckpoint(playerid)
{
    if (!gGpsActive[playerid]) return 0;
    gGpsActive[playerid] = false;
    DisablePlayerCheckpoint(playerid);
    SendClientMessage(playerid, COLOR_GREEN, "وصلت إلى وجهتك.");
    return 1;
}
