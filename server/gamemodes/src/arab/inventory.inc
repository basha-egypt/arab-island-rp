/*
    Arab Island RP - bag (inventory), saved in the "inventory" table.

    The Arab Island client shows the bag as a phone-style screen. The server
    sends its contents as a hidden message:
        #ARINV:sandwich:3,water:2,phone:1,id:1,money:5000
    (never shown in chat). The bag screen calls these commands:
        /use <item>              sandwich, water, cigs, repairkit
        /buy                     shop list (only at a shop door, see job_cargo.inc)
    Food and water come only from the bag. Smoking (cigs) lasts SMOKE_TIME_S:
    a cigarette in the hand + a smoke puff (attached objects) and a drag
    animation with SYNC_ALL, so every player around sees it.
        /dropitem <item> <qty>
        /invsync                 resend the bag (when the screen opens)
*/

#if defined _arab_inventory_included
    #endinput
#endif
#define _arab_inventory_included

#define INV_ITEMS           7

forward bool:Smoke_Active(playerid);
#define DIALOG_SHOP         141

#define SMOKE_TIME_S        120     // one cigarette lasts about 2 minutes
#define SMOKE_DRAG_S        12      // a drag (animation + smoke) every 12 s
#define SMOKE_EXHALE_MS     2300    // after the drag starts: the hand is down again, the smoke comes out
#define SMOKE_PUFF_MS       3500    // how long the smoke comes out of the mouth
#define SMOKE_SLOT_TIP      6       // attached object slots (9 = cargo box)
#define SMOKE_SLOT_CIG      7
#define SMOKE_SLOT_PUFF     8
#define SMOKE_SLOT_PUFF2    5       // second exhale particle (a puff cloud, so the breath is easy to see)
#define SMOKE_SLOT_TIP2     4       // second particle on the tip: denser smoke
#define SMOKE_PUFF2_MODEL   18716   // prt_smoke_expand: a puff that spreads out
#define CIG_MODEL           19625   // Ciggy1 (SA-MP, made to be held; 7.7 cm along its Y axis)
#define SMOKE_MODEL         18673   // cigarette_smoke (SA-MP particle)

// where the cigarette, the smoke from its tip and the exhaled smoke sit:
// bone, x, y, z, rx, ry, rz. Admins can tune them live with /cigadj (no rebuild).
static gSmokeBone[3] = { 6, 6, 2 };
static Float:gSmokePos[3][6] =
{
    { 0.090, 0.020, 0.005,   90.0, 0.0, 0.0 },   // cigarette between the fingers, pointing out of the hand
    { 0.090, 0.020, 1.539,  180.0, 0.0, 0.0 },   // smoke from the burning tip: the effect sits 1.611 m up the object Z, flipped onto the cigarette (hand -Z)
    { 0.070, 0.000, -1.510,   0.0, 0.0, 0.0 }    // breath out of the mouth: head bone X is up, Z forward, so it streams forward
};

static Smoke_Attach(playerid, which)
{
    new slot = which == 0 ? SMOKE_SLOT_CIG : (which == 1 ? SMOKE_SLOT_TIP : SMOKE_SLOT_PUFF);
    new model = which == 0 ? CIG_MODEL : SMOKE_MODEL;
    // scale stays 1: the smoke effect sits 1.611 m up the object's Z axis and a
    // scale moves it with it (1.6 put the breath a metre away from the mouth)
    SetPlayerAttachedObject(playerid, slot, model, gSmokeBone[which],
        gSmokePos[which][0], gSmokePos[which][1], gSmokePos[which][2],
        gSmokePos[which][3], gSmokePos[which][4], gSmokePos[which][5], 1.0, 1.0, 1.0);
    // both smoke models carry their effect at the same 1.611 m offset, so the
    // second one sits on exactly the same spot
    if (which == 1)
        SetPlayerAttachedObject(playerid, SMOKE_SLOT_TIP2, SMOKE_MODEL, gSmokeBone[1],
            gSmokePos[1][0], gSmokePos[1][1], gSmokePos[1][2], gSmokePos[1][3], gSmokePos[1][4], gSmokePos[1][5], 1.0, 1.0, 1.0);
    else if (which == 2)
        SetPlayerAttachedObject(playerid, SMOKE_SLOT_PUFF2, SMOKE_PUFF2_MODEL, gSmokeBone[2],
            gSmokePos[2][0], gSmokePos[2][1], gSmokePos[2][2], gSmokePos[2][3], gSmokePos[2][4], gSmokePos[2][5], 1.0, 1.0, 1.0);
}

static const gItemKey[INV_ITEMS][] = { "sandwich", "water", "phone", "id", "repairkit", "carkey", "cigs" };
static const gItemName[INV_ITEMS][] = { "شطيرة", "ماء", "هاتف", "الهوية", "عدة تصليح", "مفتاح السيارة", "سجائر" };
static const gItemStart[INV_ITEMS] = { 3, 3, 1, 1, 1, 0, 5 };

// shop: item, amount, price
static const gShopList[][3] = { {0, 1, 40}, {1, 1, 15}, {6, 5, 50}, {4, 1, 250} };

static gSmokeLeft[MAX_PLAYERS];
static gSmokeTimer[MAX_PLAYERS];
static gPuffTimer[MAX_PLAYERS];

static gItemQty[MAX_PLAYERS][INV_ITEMS];
static bool:gInvLoaded[MAX_PLAYERS];

stock Inventory_Init()
{
    DBExec("CREATE TABLE IF NOT EXISTS inventory (id INTEGER NOT NULL, item TEXT NOT NULL, qty INTEGER DEFAULT 0, PRIMARY KEY (id, item))");
}

static FindItem(const key[])
{
    for (new i = 0; i < INV_ITEMS; i++)
    {
        if (!strcmp(key, gItemKey[i], true)) return i;
    }
    return -1;
}

static SaveItem(playerid, item)
{
    new query[128];
    format(query, sizeof query, "INSERT OR REPLACE INTO inventory (id, item, qty) VALUES (%d, '%s', %d)",
        Player[playerid][pID], gItemKey[item], gItemQty[playerid][item]);
    DBExec(query);
}

stock Inventory_Sync(playerid)
{
    if (!IsLogged(playerid) || !gInvLoaded[playerid]) return 0;
    new line[144] = "#ARINV:", part[32];
    for (new i = 0; i < INV_ITEMS; i++)
    {
        if (gItemQty[playerid][i] <= 0) continue;
        format(part, sizeof part, "%s:%d,", gItemKey[i], gItemQty[playerid][i]);
        strcat(line, part);
    }
    format(part, sizeof part, "money:%d", Player[playerid][pMoney]);
    strcat(line, part);
    SendClientMessage(playerid, -1, line);
    return 1;
}

stock Inventory_OnSpawn(playerid)
{
    Smoke_Stop(playerid, false);   // after a death / respawn
    if (!gInvLoaded[playerid])
    {
        for (new i = 0; i < INV_ITEMS; i++) gItemQty[playerid][i] = 0;

        new query[96], bool:any = false, bool:hasCigs = false;
        format(query, sizeof query, "SELECT item, qty FROM inventory WHERE id=%d", Player[playerid][pID]);
        new DBResult:r = DB_ExecuteQuery(gDB, query);
        if (r != DBResult:0)
        {
            new rows = DB_GetRowCount(r), key[24];
            for (new row = 0; row < rows; row++)
            {
                DB_GetFieldString(r, 0, key, sizeof key);
                new item = FindItem(key);
                if (item != -1) gItemQty[playerid][item] = DB_GetFieldInt(r, 1);
                if (item == 6) hasCigs = true;
                any = true;
                DB_SelectNextRow(r);
            }
            DB_FreeResultSet(r);
        }
        gInvLoaded[playerid] = true;

        if (any && !hasCigs) // accounts from before cigarettes existed: the starter pack once
        {
            gItemQty[playerid][6] = gItemStart[6];
            SaveItem(playerid, 6);
        }
        if (!any) // first time: starter bag
        {
            for (new i = 0; i < INV_ITEMS; i++)
            {
                gItemQty[playerid][i] = gItemStart[i];
                SaveItem(playerid, i);
            }
        }
    }
    Inventory_Sync(playerid);
}

stock Inventory_OnDisconnect(playerid)
{
    Smoke_Stop(playerid, false);
    gInvLoaded[playerid] = false;
}

// ---- smoking (seen by everyone: attached objects + SYNC_ALL animation) ----
stock bool:Smoke_Active(playerid) return gSmokeTimer[playerid] != 0;

stock Smoke_Stop(playerid, bool:tell)
{
    if (gSmokeTimer[playerid]) { KillTimer(gSmokeTimer[playerid]); gSmokeTimer[playerid] = 0; }
    if (gPuffTimer[playerid]) { KillTimer(gPuffTimer[playerid]); gPuffTimer[playerid] = 0; }
    gSmokeLeft[playerid] = 0;
    if (!IsPlayerConnected(playerid)) return;
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_CIG);
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_TIP);
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_TIP2);
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF);
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF2);
    if (tell)
    {
        new msg[96];
        format(msg, sizeof msg, "* %s يطفئ السيجارة.", GetRPName(playerid));
        ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
    }
}

static Smoke_Drag(playerid)
{
    // drag only on foot and when no other animation is playing (sitting, carrying...)
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT && GetPlayerSpecialAction(playerid) == SPECIAL_ACTION_NONE)
    {
        new idx = GetPlayerAnimationIndex(playerid), lib[32], anim[32];
        if (idx == 0 || (GetAnimationName(idx, lib, sizeof lib, anim, sizeof anim) && !strcmp(lib, "PED", true)))
            ApplyAnimation(playerid, "SMOKING", "M_smk_drag", 4.1, false, true, true, false, 0, SYNC_ALL);
    }
    // breathe in with the drag, then (hand back down) breathe the smoke out of the mouth
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF);
    RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF2);
    if (gPuffTimer[playerid]) KillTimer(gPuffTimer[playerid]);
    gPuffTimer[playerid] = SetTimerEx("Smoke_Exhale", SMOKE_EXHALE_MS, false, "i", playerid);
}

forward Smoke_Exhale(playerid);
public Smoke_Exhale(playerid)
{
    gPuffTimer[playerid] = 0;
    if (!IsPlayerConnected(playerid) || !Smoke_Active(playerid)) return 0;
    Smoke_Attach(playerid, 2);
    gPuffTimer[playerid] = SetTimerEx("Smoke_PuffEnd", SMOKE_PUFF_MS, false, "i", playerid);
    return 1;
}

forward Smoke_PuffEnd(playerid);
public Smoke_PuffEnd(playerid)
{
    gPuffTimer[playerid] = 0;
    if (IsPlayerConnected(playerid)) { RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF); RemovePlayerAttachedObject(playerid, SMOKE_SLOT_PUFF2); }
    return 1;
}

forward Smoke_Tick(playerid);
public Smoke_Tick(playerid)
{
    if (!IsPlayerConnected(playerid)) { Smoke_Stop(playerid, false); return 0; }
    gSmokeLeft[playerid] -= SMOKE_DRAG_S;
    if (gSmokeLeft[playerid] <= 0)
    {
        Smoke_Stop(playerid, false);
        SendClientMessage(playerid, COLOR_GREY, "انتهت السيجارة.");
        return 1;
    }
    Smoke_Drag(playerid);
    return 1;
}

// optional tuning file scriptfiles/smoke_pos.txt: "which bone x y z rx ry rz" per line
// (which: 0 cigarette, 1 tip smoke, 2 exhaled smoke). Read on every new cigarette.
static Smoke_LoadCfg()
{
    new File:f = fopen("smoke_pos.txt", io_read);
    if (!f) return;
    new line[128], t[8][16];
    while (fread(f, line))
    {
        new n = 0, i = 0, len = strlen(line);
        while (n < 8 && i < len)
        {
            while (i < len && (line[i] == ' ' || line[i] == 9)) i++;
            new j = 0;
            while (i < len && line[i] > ' ' && j < 15) t[n][j++] = line[i++];
            t[n][j] = EOS;
            if (j) n++;
        }
        if (n < 8) continue;
        new w = strval(t[0]);
        if (w < 0 || w > 2) continue;
        gSmokeBone[w] = strval(t[1]);
        for (new k = 0; k < 6; k++) gSmokePos[w][k] = floatstr(t[2 + k]);
    }
    fclose(f);
}

static bool:Smoke_Start(playerid)
{
    Smoke_LoadCfg();
    if (Smoke_Active(playerid)) return false;
    // cigarette between the fingers of the right hand
    Smoke_Attach(playerid, 0);
    Smoke_Attach(playerid, 1);
    gSmokeLeft[playerid] = SMOKE_TIME_S;
    gSmokeTimer[playerid] = SetTimerEx("Smoke_Tick", SMOKE_DRAG_S * 1000, true, "i", playerid);
    Smoke_Drag(playerid);
    return true;
}

// interiors.inc: shops inside the buildings
stock Inventory_GiveIndex(playerid, item, amount)
{
    if (item < 0 || item >= INV_ITEMS || amount <= 0 || !gInvLoaded[playerid]) return 0;
    gItemQty[playerid][item] += amount;
    SaveItem(playerid, item);
    Inventory_Sync(playerid);
    return 1;
}

stock Inventory_ItemName(item, dest[], size)
{
    dest[0] = 0;
    if (item >= 0 && item < INV_ITEMS) strcat(dest, gItemName[item], size);
}

// is the player at a shop door? (shops of the cargo job)
stock Inventory_Buy(playerid) return Inventory_OpenShop(playerid);

static Inventory_OpenShop(playerid)
{
    // the shops are walk-in now (interiors.inc): buy at the counter inside
    if (Interiors_Find(playerid) == 3) return Interiors_OpenShop(playerid), 1;
    return SendClientMessage(playerid, COLOR_GREY, "ادخل أي سوبر ماركت 24/7 واشترِ من الكاشير بالداخل."), 1;
}

static stock Inventory_OpenDoorShop(playerid)
{
    new body[256], line[64];
    for (new i = 0; i < sizeof gShopList; i++)
    {
        format(line, sizeof line, "%s × %d\t$%d\n", gItemName[gShopList[i][0]], gShopList[i][1], gShopList[i][2]);
        strcat(body, line);
    }
    ShowPlayerDialog(playerid, DIALOG_SHOP, DIALOG_STYLE_TABLIST, "المتجر", body, "شراء", "إغلاق");
    return 1;
}

stock Inventory_OnDialog(playerid, dialogid, response, listitem)
{
    if (dialogid != DIALOG_SHOP) return 0;
    if (!response || listitem < 0 || listitem >= sizeof gShopList) return 1;
    if (!Cargo_NearShop(playerid, 4.0)) return 1;
    new item = gShopList[listitem][0], amount = gShopList[listitem][1], price = gShopList[listitem][2], msg[96];
    if (Player[playerid][pMoney] < price)
        return SendClientMessage(playerid, COLOR_GREY, "لا تملك مالًا كافيًا."), 1;
    GiveMoney(playerid, -price);
    gItemQty[playerid][item] += amount;
    SaveItem(playerid, item);
    format(msg, sizeof msg, "اشتريت %s × %d بـ $%d. تجدها في الحقيبة.", gItemName[item], amount, price);
    SendClientMessage(playerid, COLOR_GREEN, msg);
    Inventory_Sync(playerid);
    Inventory_OpenShop(playerid);  // keep the list open for the next buy
    return 1;
}

// use an item by key (also /eat and /drink)
stock Inventory_UseKey(playerid, const key[])
{
    new item = FindItem(key);
    if (item == -1) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /use [sandwich | water | cigs | repairkit]"), 1;
    return Inventory_UseItem(playerid, item);
}

stock Inventory_UseItem(playerid, item)
{
    new msg[144];
    if (item < 0 || item >= INV_ITEMS) return 1;
    if (gItemQty[playerid][item] <= 0)
    {
        if (item == 0 || item == 1 || item == 6)
            return SendClientMessage(playerid, COLOR_GREY, "لا تملك هذا الغرض. اشترِه من أي متجر (24/7) بالأمر /buy عند الباب."), 1;
        return SendClientMessage(playerid, COLOR_GREY, "لا تملك هذا الغرض."), 1;
    }

    if (item == 0) // sandwich
    {
        Hud_AddNeed(playerid, 0, 35);
        ApplyAnimation(playerid, "FOOD", "EAT_Burger", 4.1, false, false, false, false, 0, SYNC_ALL);
        format(msg, sizeof msg, "* %s يأكل شطيرة.", GetRPName(playerid));
    }
    else if (item == 1) // water
    {
        Hud_AddNeed(playerid, 1, 40);
        ApplyAnimation(playerid, "BAR", "dnk_stndM_loop", 4.1, false, false, false, false, 0, SYNC_ALL);
        format(msg, sizeof msg, "* %s يشرب الماء.", GetRPName(playerid));
    }
    else if (item == 6) // cigarette: about 2 minutes, again = put it out
    {
        if (Smoke_Active(playerid)) { Smoke_Stop(playerid, true); return 1; }
        if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT && GetPlayerState(playerid) != PLAYER_STATE_DRIVER
            && GetPlayerState(playerid) != PLAYER_STATE_PASSENGER) return 1;
        Smoke_Start(playerid);
        format(msg, sizeof msg, "* %s يُشعل سيجارة.", GetRPName(playerid));
    }
    else if (item == 5) // car key: lock / unlock your car, the key stays in the bag
    {
        return Keys_ToggleLock(playerid), 1;
    }
    else if (item == 4) // repair kit
    {
        if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
            return SendClientMessage(playerid, COLOR_GREY, "يجب أن تكون سائق السيارة التي تريد إصلاحها."), 1;
        RepairVehicle(GetPlayerVehicleID(playerid));
        format(msg, sizeof msg, "* %s يصلح سيارته.", GetRPName(playerid));
    }
    else
    {
        return SendClientMessage(playerid, COLOR_GREY, "لا يمكن استخدام هذا الغرض بهذه الطريقة."), 1;
    }

    gItemQty[playerid][item]--;
    SaveItem(playerid, item);
    ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
    Inventory_Sync(playerid);
    return 1;
}

stock Inventory_OnCommand(playerid, const cmd[], const params[])
{
    new msg[144];

    if (!strcmp(cmd, "/invsync", true)) return Inventory_Sync(playerid), 1;

    if (!strcmp(cmd, "/use", true)) return Inventory_UseKey(playerid, params), 1;
    if (!strcmp(cmd, "/buy", true)) return Inventory_OpenShop(playerid), 1;
    if (!strcmp(cmd, "/smoke", true)) return Inventory_UseKey(playerid, "cigs"), 1;
    // admin: /cigadj <0 cigarette | 1 tip smoke | 2 exhale> <bone> <x> <y> <z> <rx> <ry> <rz>
    if (!strcmp(cmd, "/cigadj", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        new t[9][16], n = 0, i = 0, len = strlen(params);
        while (n < 9 && i < len)
        {
            while (i < len && params[i] == ' ') i++;
            new j = 0;
            while (i < len && params[i] != ' ' && j < 15) t[n][j++] = params[i++];
            t[n][j] = EOS;
            if (j) n++;
        }
        if (n < 8)
        {
            new m[144];
            for (new w = 0; w < 3; w++)
            {
                format(m, sizeof m, "/cigadj %d %d %.3f %.3f %.3f %.1f %.1f %.1f", w, gSmokeBone[w],
                    gSmokePos[w][0], gSmokePos[w][1], gSmokePos[w][2], gSmokePos[w][3], gSmokePos[w][4], gSmokePos[w][5]);
                SendClientMessage(playerid, COLOR_GREY, m);
            }
            return 1;
        }
        new w = strval(t[0]);
        if (w < 0 || w > 2) return 1;
        gSmokeBone[w] = strval(t[1]);
        for (new k = 0; k < 6; k++) gSmokePos[w][k] = floatstr(t[2 + k]);
        if (Smoke_Active(playerid) || w == 2) Smoke_Attach(playerid, w);
        SendClientMessage(playerid, COLOR_GREEN, "تم. (يُطبق على الجميع حتى إعادة تشغيل الخادم)");
        return 1;
    }
    if (!strcmp(cmd, "/stopsmoke", true))
    {
        if (Smoke_Active(playerid)) Smoke_Stop(playerid, true);
        return 1;
    }

    if (!strcmp(cmd, "/dropitem", true))
    {
        new split = strfind(params, " "), key[24], amount = 1;
        if (split == -1) strmid(key, params, 0, strlen(params), sizeof key);
        else
        {
            strmid(key, params, 0, split, sizeof key);
            amount = strval(params[split + 1]);
        }
        new item = FindItem(key);
        if (item == -1 || amount <= 0) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /dropitem [الغرض] [العدد]"), 1;
        if (amount > gItemQty[playerid][item]) amount = gItemQty[playerid][item];
        if (amount <= 0) return 1;
        gItemQty[playerid][item] -= amount;
        SaveItem(playerid, item);
        format(msg, sizeof msg, "تخلّصت من %d × %s.", amount, gItemName[item]);
        SendClientMessage(playerid, COLOR_GREY, msg);
        Inventory_Sync(playerid);
        return 1;
    }
    return 0;
}

// give an item by key (dealer.inc gives the car key with every bought car)
stock Inventory_Give(playerid, const key[], qty)
{
    new item = FindItem(key);
    if (item == -1 || !gInvLoaded[playerid]) return 0;
    gItemQty[playerid][item] += qty;
    if (gItemQty[playerid][item] < 0) gItemQty[playerid][item] = 0;
    SaveItem(playerid, item);
    Inventory_Sync(playerid);
    return 1;
}
