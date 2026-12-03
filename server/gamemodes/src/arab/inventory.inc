/*
    Arab Island RP - bag (inventory), saved in the "inventory" table.

    The Arab Island client shows the bag as a phone-style screen. The server
    sends its contents as a hidden message:
        #ARINV:sandwich:3,water:2,phone:1,id:1,money:5000
    (never shown in chat). The bag screen calls these commands:
        /use <item>              sandwich, water, repairkit
        /dropitem <item> <qty>
        /invsync                 resend the bag (when the screen opens)
*/

#if defined _arab_inventory_included
    #endinput
#endif
#define _arab_inventory_included

#define INV_ITEMS           6

static const gItemKey[INV_ITEMS][] = { "sandwich", "water", "phone", "id", "repairkit", "carkey" };
static const gItemName[INV_ITEMS][] = { "شطيرة", "ماء", "هاتف", "الهوية", "عدة تصليح", "مفتاح السيارة" };
static const gItemStart[INV_ITEMS] = { 3, 3, 1, 1, 1, 0 };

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
    if (!gInvLoaded[playerid])
    {
        for (new i = 0; i < INV_ITEMS; i++) gItemQty[playerid][i] = 0;

        new query[96], bool:any = false;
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
                any = true;
                DB_SelectNextRow(r);
            }
            DB_FreeResultSet(r);
        }
        gInvLoaded[playerid] = true;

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
    gInvLoaded[playerid] = false;
}

stock Inventory_OnCommand(playerid, const cmd[], const params[])
{
    new msg[144];

    if (!strcmp(cmd, "/invsync", true)) return Inventory_Sync(playerid), 1;

    if (!strcmp(cmd, "/use", true))
    {
        new item = FindItem(params);
        if (item == -1) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /use [sandwich | water | repairkit]"), 1;
        if (gItemQty[playerid][item] <= 0) return SendClientMessage(playerid, COLOR_GREY, "لا تملك هذا الغرض."), 1;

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
