/*
    Arab Island RP - buildings you walk into: 24/7 supermarkets, clothes
    shop, bar, police station, hospital.

    At the door the big action button shows "enter" ("#ARACT:enter"); inside,
    at the door again, it shows "exit"; at the counter it shows "shop" and
    opens the list of that place (food, clothes, ID card, treatment, ...).
    Every building has its own virtual world, so two shops that use the same
    GTA interior never meet.

    Admin: /tpi <n> [c] jumps inside building n (c: to its counter), /tpo <n> to its door.
*/

#if defined _arab_interiors_included
    #endinput
#endif
#define _arab_interiors_included

#define DIALOG_BLD_SHOP     150
#define BLD_DOOR_RANGE      2.0
#define BLD_COUNTER_RANGE   1.8
#define BLD_VW_BASE         500
#define BLD_MAPICON_BASE    50

enum { BLD_247, BLD_CLOTHES, BLD_BAR, BLD_POLICE, BLD_HOSPITAL }

enum E_BUILDING
{
    bName[32],
    bKind,
    Float:bOutX, Float:bOutY, Float:bOutZ, Float:bOutA,   // door outside (also where you come out)
    bInt,
    Float:bInX, Float:bInY, Float:bInZ, Float:bInA,       // door inside (also where you come in)
    Float:bBuyX, Float:bBuyY, Float:bBuyZ,                // counter
    bIcon
};

// outside door = the door of the cargo job shops (job_cargo.inc gShops), so the
// deliveries still go to the same doors
static const gBld[][E_BUILDING] =
{
    { "سوبر ماركت 24/7",  BLD_247,      1.9, 727.0, 5.97, 0.0,     17, -25.88, -185.87, 1003.55, 0.0,     -23.10, -187.40, 1003.55, 17 },
    { "سوبر ماركت 24/7",  BLD_247,      -101.7, 869.6, 7.36, 90.0,     17, -25.88, -185.87, 1003.55, 0.0,     -23.10, -187.40, 1003.55, 17 },
    { "سوبر ماركت 24/7",  BLD_247,      -264.6, 811.5, 10.73, 180.0,   17, -25.88, -185.87, 1003.55, 0.0,     -23.10, -187.40, 1003.55, 17 },
    { "متجر ملابس بينكو", BLD_CLOTHES,  -250.0, 652.8, 11.49, 0.0,     15, 207.74, -111.42, 1005.13, 0.0,     207.60, -100.30, 1005.26, 45 },
    { "بار",              BLD_BAR,      -101.7, 584.2, 8.73, 0.0,     11, 501.98, -69.15, 998.76, 180.0,     497.50, -75.50, 998.76, 49 },
    { "مركز الشرطة",      BLD_POLICE,   -138.5, 845.0, 8.0, 180.0,     6, 246.78, 63.90, 1003.64, 0.0,       250.20, 67.50, 1003.64, 30 },
    { "المستشفى",         BLD_HOSPITAL, -411.0, 883.8, 13.8, 0.0,     3, 384.81, 173.80, 1008.38, 90.0,     361.80, 173.60, 1008.38, 22 }
};

// what the counter of each kind sells: type, value, amount, price
// type 0 = bag item (inventory.inc item index), 1 = treatment, 2 = clothes (skin id)
enum { SELL_ITEM, SELL_HEAL, SELL_SKIN }
forward bool:Skin_IsFemale(skin);
static const gSell[][5] =
{
    // kind          type        value amount price
    { BLD_247,       SELL_ITEM,  0,  1,  40 },    // sandwich
    { BLD_247,       SELL_ITEM,  1,  1,  15 },    // water
    { BLD_247,       SELL_ITEM,  6,  5,  50 },    // cigarettes
    { BLD_247,       SELL_ITEM,  4,  1, 250 },    // repair kit
    { BLD_247,       SELL_ITEM,  2,  1, 300 },    // phone
    { BLD_BAR,       SELL_ITEM,  1,  1,  20 },
    { BLD_BAR,       SELL_ITEM,  0,  1,  50 },
    { BLD_BAR,       SELL_ITEM,  6,  5,  60 },
    { BLD_POLICE,    SELL_ITEM,  3,  1, 100 },    // replacement ID card
    { BLD_HOSPITAL,  SELL_HEAL,  100, 1, 150 },   // full treatment
    { BLD_HOSPITAL,  SELL_HEAL,  50, 1,  70 },    // first aid
    { BLD_CLOTHES,   SELL_SKIN,  60, 1, 200 },    // the server's own (mod) skins
    { BLD_CLOTHES,   SELL_SKIN,  56, 1, 200 },
    { BLD_CLOTHES,   SELL_SKIN,  7,  1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  23, 1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  29, 1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  46, 1, 180 },
    { BLD_CLOTHES,   SELL_SKIN,  98, 1, 250 },
    { BLD_CLOTHES,   SELL_SKIN,  101, 1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  170, 1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  12, 1, 180 },
    { BLD_CLOTHES,   SELL_SKIN,  40, 1, 150 },
    { BLD_CLOTHES,   SELL_SKIN,  91, 1, 200 },
    { BLD_CLOTHES,   SELL_SKIN,  93, 1, 180 },
    { BLD_CLOTHES,   SELL_SKIN,  192, 1, 200 }
};

static gInside[MAX_PLAYERS] = { -1, ... };
static gExitPickup[sizeof gBld] = { -1, ... };
static gEnterTick[MAX_PLAYERS];   // walking onto the exit arrow right after coming in must not throw you out
static gMenu[MAX_PLAYERS][sizeof gSell];   // dialog row -> gSell index
static gMenuRows[MAX_PLAYERS];

stock Bld_VW(b) return BLD_VW_BASE + b;

stock Interiors_Init()
{
    new text[96];
    for (new b = 0; b < sizeof gBld; b++)
    {
        // outside: an entrance arrow + the name
        CreatePickup(1318, 1, gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutZ], 0);
        format(text, sizeof text, "%s\nاقترب واضغط زر الدخول", gBld[b][bName]);
        Create3DTextLabel(text, COLOR_YELLOW, gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutZ] + 0.7, 15.0, 0, true);
        // inside: the way out, and the counter
        gExitPickup[b] = CreatePickup(1318, 1, gBld[b][bInX], gBld[b][bInY], gBld[b][bInZ], Bld_VW(b));
        Create3DTextLabel("الخروج", COLOR_WHITE, gBld[b][bInX], gBld[b][bInY], gBld[b][bInZ] + 0.7, 10.0, Bld_VW(b), true);
        CreatePickup(1239, 1, gBld[b][bBuyX], gBld[b][bBuyY], gBld[b][bBuyZ], Bld_VW(b));
        if (gBld[b][bKind] == BLD_HOSPITAL) format(text, sizeof text, "العلاج\nاضغط الزر");
        else if (gBld[b][bKind] == BLD_POLICE) format(text, sizeof text, "استخراج الهوية\nاضغط الزر");
        else format(text, sizeof text, "الكاشير\nاضغط الزر للشراء");
        Create3DTextLabel(text, COLOR_GREEN, gBld[b][bBuyX], gBld[b][bBuyY], gBld[b][bBuyZ] + 0.7, 10.0, Bld_VW(b), true);
    }
}

stock Interiors_OnSpawn(playerid)
{
    gInside[playerid] = -1;
    for (new b = 0; b < sizeof gBld; b++)
        SetPlayerMapIcon(playerid, BLD_MAPICON_BASE + b, gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutZ], gBld[b][bIcon], 0, MAPICON_LOCAL);
}

stock Interiors_OnDisconnect(playerid)
{
    gInside[playerid] = -1;
}

// the building the player is really inside (-1: none). Teleports, jail and
// admin moves leave the building without the exit door: forget it then.
stock Interiors_Inside(playerid)
{
    new b = gInside[playerid];
    if (b == -1)
    {
        // lost track (respawn / reconnect / jail release inside a shop): every
        // building has its own world, so the world says which one he is in
        b = GetPlayerVirtualWorld(playerid) - BLD_VW_BASE;
        if (b < 0 || b >= sizeof gBld || GetPlayerInterior(playerid) != gBld[b][bInt]) return -1;
        gInside[playerid] = b;
        return b;
    }
    if (GetPlayerInterior(playerid) != gBld[b][bInt] || GetPlayerVirtualWorld(playerid) != Bld_VW(b))
    {
        gInside[playerid] = -1;
        return -1;
    }
    return b;
}

// database.inc SavePlayer: a player saved inside comes back at the outside door
stock bool:Interiors_SavePos(playerid)
{
    new b = Interiors_Inside(playerid);
    if (b == -1) return false;
    Bld_Step(gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutA], Player[playerid][pX], Player[playerid][pY]);
    Player[playerid][pZ] = gBld[b][bOutZ];
    Player[playerid][pA] = gBld[b][bOutA];
    Player[playerid][pInterior] = 0;
    return true;
}

// places.inc: which button to show here. 1 enter, 2 exit, 3 counter, 0 none
stock Interiors_Find(playerid)
{
    new b = Interiors_Inside(playerid);
    if (b != -1)
    {
        // the door and the counter can be close (24/7): the nearer one wins
        new Float:door = GetPlayerDistanceFromPoint(playerid, gBld[b][bInX], gBld[b][bInY], gBld[b][bInZ]);
        new Float:counter = GetPlayerDistanceFromPoint(playerid, gBld[b][bBuyX], gBld[b][bBuyY], gBld[b][bBuyZ]);
        if (counter <= BLD_COUNTER_RANGE && counter < door) return 3;
        if (door <= BLD_DOOR_RANGE) return 2;
        if (counter <= BLD_COUNTER_RANGE) return 3;
        return 0;
    }
    if (GetPlayerVirtualWorld(playerid) != 0 || GetPlayerInterior(playerid) != 0) return 0;
    return Interiors_DoorNear(playerid) != -1 ? 1 : 0;
}

static Interiors_DoorNear(playerid)
{
    for (new b = 0; b < sizeof gBld; b++)
        if (IsPlayerInRangeOfPoint(playerid, BLD_DOOR_RANGE, gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutZ])) return b;
    return -1;
}

// a point 2.8 m in front of a door, facing away from it
static Bld_Step(Float:x, Float:y, Float:a, &Float:ox, &Float:oy)
{
    ox = x + 2.8 * floatsin(-a, degrees);
    oy = y + 2.8 * floatcos(-a, degrees);
}

stock Interiors_Enter(playerid, b)
{
    if (b < 0 || b >= sizeof gBld) return 0;
    new Float:x, Float:y;
    Bld_Step(gBld[b][bInX], gBld[b][bInY], gBld[b][bInA], x, y);
    gInside[playerid] = b;
    gEnterTick[playerid] = GetTickCount();
    SetPlayerInterior(playerid, gBld[b][bInt]);
    SetPlayerVirtualWorld(playerid, Bld_VW(b));
    SetPlayerPos(playerid, x, y, gBld[b][bInZ]);
    SetPlayerFacingAngle(playerid, gBld[b][bInA]);
    SetCameraBehindPlayer(playerid);
    // the room loads around the player: hold still a moment so nobody falls through
    TogglePlayerControllable(playerid, false);
    SetTimerEx("Interiors_Unfreeze", 900, false, "i", playerid);
    return 1;
}

stock Interiors_Exit(playerid)
{
    new b = gInside[playerid];
    if (b == -1) return 0;
    new Float:x, Float:y;
    Bld_Step(gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutA], x, y);
    gInside[playerid] = -1;
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, x, y, gBld[b][bOutZ]);
    SetPlayerFacingAngle(playerid, gBld[b][bOutA]);
    SetCameraBehindPlayer(playerid);
    TogglePlayerControllable(playerid, false);
    SetTimerEx("Interiors_Unfreeze", 600, false, "i", playerid);
    return 1;
}

// walking onto the exit arrow inside takes you out (like the doors in GTA),
// in case the button is hidden or missed
stock Interiors_OnPickup(playerid, pickupid)
{
    new b = Interiors_Inside(playerid);
    if (b == -1 || pickupid != gExitPickup[b]) return 0;
    if (GetTickCount() - gEnterTick[playerid] < 3000) return 1;
    Interiors_Exit(playerid);
    return 1;
}

forward Interiors_Unfreeze(playerid);
public Interiors_Unfreeze(playerid)
{
    if (IsPlayerConnected(playerid)) TogglePlayerControllable(playerid, true);
    return 1;
}

// places.inc "/act"
stock Interiors_Act(playerid)
{
    switch (Interiors_Find(playerid))
    {
        case 1: Interiors_Enter(playerid, Interiors_DoorNear(playerid));
        case 2: Interiors_Exit(playerid);
        case 3: Interiors_OpenShop(playerid);
    }
    return 1;
}

static Sell_Name(s, dest[], size)
{
    switch (gSell[s][1])
    {
        case SELL_ITEM:
        {
            new item[32];
            Inventory_ItemName(gSell[s][2], item, sizeof item);
            if (gSell[s][3] > 1) format(dest, size, "%s × %d", item, gSell[s][3]);
            else format(dest, size, "%s", item);
        }
        case SELL_HEAL:
        {
            if (gSell[s][2] >= 100) format(dest, size, "علاج كامل");
            else format(dest, size, "إسعافات أولية");
        }
        case SELL_SKIN:
        {
            // "men's outfit 3" / "women's outfit 2", counted in list order
            new bool:female = Skin_IsFemale(gSell[s][2]), n = 0;
            for (new i = 0; i <= s; i++)
                if (gSell[i][1] == SELL_SKIN && Skin_IsFemale(gSell[i][2]) == female) n++;
            if (female) format(dest, size, "طقم نسائي %d", n);
            else format(dest, size, "طقم رجالي %d", n);
        }
    }
}

stock bool:Skin_IsFemale(skin)
{
    switch (skin)
    {
        case 9 .. 13, 31, 38 .. 41, 53 .. 56, 63 .. 65, 69, 75 .. 77, 85, 87 .. 93, 129 .. 131, 138 .. 141, 145, 148, 150 .. 152, 157, 169, 172, 178, 190 .. 199, 201, 205, 207, 211, 214 .. 216, 218, 219, 224 .. 226, 231 .. 233, 237, 238, 243 .. 246, 251, 256, 257, 263, 298: return true;
    }
    return false;
}

stock Interiors_OpenShop(playerid)
{
    new b = Interiors_Inside(playerid);
    if (b == -1) return 0;
    new body[1024], line[80], name[48];
    gMenuRows[playerid] = 0;
    for (new s = 0; s < sizeof gSell; s++)
    {
        if (gSell[s][0] != gBld[b][bKind]) continue;
        Sell_Name(s, name, sizeof name);
        format(line, sizeof line, "%s\t$%d\n", name, gSell[s][4]);
        strcat(body, line);
        gMenu[playerid][gMenuRows[playerid]++] = s;
    }
    ShowPlayerDialog(playerid, DIALOG_BLD_SHOP, DIALOG_STYLE_TABLIST, gBld[b][bName], body, "شراء", "إغلاق");
    return 1;
}

stock Interiors_OnDialog(playerid, dialogid, response, listitem)
{
    if (dialogid != DIALOG_BLD_SHOP) return 0;
    if (!response || listitem < 0 || listitem >= gMenuRows[playerid]) return 1;
    new b = Interiors_Inside(playerid);
    if (b == -1 || !IsPlayerInRangeOfPoint(playerid, BLD_COUNTER_RANGE + 1.0, gBld[b][bBuyX], gBld[b][bBuyY], gBld[b][bBuyZ])) return 1;
    new s = gMenu[playerid][listitem], price = gSell[s][4], name[48], msg[128];
    if (gSell[s][0] != gBld[b][bKind]) return 1;
    if (Player[playerid][pMoney] < price) return SendClientMessage(playerid, COLOR_GREY, "لا تملك مالًا كافيًا."), 1;
    Sell_Name(s, name, sizeof name);
    switch (gSell[s][1])
    {
        case SELL_ITEM:
        {
            GiveMoney(playerid, -price);
            Inventory_GiveIndex(playerid, gSell[s][2], gSell[s][3]);
            format(msg, sizeof msg, "اشتريت %s بـ $%d. تجدها في الحقيبة.", name, price);
        }
        case SELL_HEAL:
        {
            new Float:hp; GetPlayerHealth(playerid, hp);
            if (hp >= float(gSell[s][2])) return SendClientMessage(playerid, COLOR_GREY, "صحتك جيدة، لا تحتاج هذا العلاج."), 1;
            GiveMoney(playerid, -price);
            SetPlayerHealth(playerid, float(gSell[s][2]));
            format(msg, sizeof msg, "تم علاجك (%s) بـ $%d.", name, price);
        }
        case SELL_SKIN:
        {
            if (Player[playerid][pSkin] == gSell[s][2]) return SendClientMessage(playerid, COLOR_GREY, "أنت تلبس هذه الملابس بالفعل."), 1;
            GiveMoney(playerid, -price);
            Player[playerid][pSkin] = gSell[s][2];
            SetPlayerSkin(playerid, gSell[s][2]);
            new query[96];
            format(query, sizeof query, "UPDATE accounts SET skin=%d WHERE id=%d", gSell[s][2], Player[playerid][pID]);
            DBExec(query);
            format(msg, sizeof msg, "اشتريت %s بـ $%d.", name, price);
        }
    }
    SavePlayer(playerid);   // the money now, like the bag item (saved right away)
    SendClientMessage(playerid, COLOR_GREEN, msg);
    if (gSell[s][1] == SELL_ITEM) Interiors_OpenShop(playerid);   // keep the list open for the next buy
    return 1;
}

stock Interiors_OnCommand(playerid, const cmd[], const params[])
{
    // way out from anywhere inside a building
    if (!strcmp(cmd, "/exit", true) || !strcmp(cmd, "/out", true))
    {
        if (Interiors_Inside(playerid) == -1) return SendClientMessage(playerid, COLOR_GREY, "أنت لست داخل مبنى."), 1;
        Interiors_Exit(playerid);
        return 1;
    }
    if (!strcmp(cmd, "/tpi", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        new b = strval(params);
        if (params[0] == '\0' || b < 0 || b >= sizeof gBld)
        {
            new msg[64];
            format(msg, sizeof msg, "الاستخدام: /tpi [0-%d]", sizeof gBld - 1);
            return SendClientMessage(playerid, COLOR_GREY, msg), 1;
        }
        if (IsPlayerInAnyVehicle(playerid)) RemovePlayerFromVehicle(playerid);
        Interiors_Enter(playerid, b);
        // "/tpi <n> c": straight to the counter
        if (strfind(params, " c", true) != -1) SetPlayerPos(playerid, gBld[b][bBuyX], gBld[b][bBuyY], gBld[b][bBuyZ]);
        return 1;
    }
    if (!strcmp(cmd, "/tpo", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        new b = strval(params);
        if (params[0] == '\0' || b < 0 || b >= sizeof gBld) return 1;
        if (IsPlayerInAnyVehicle(playerid)) RemovePlayerFromVehicle(playerid);
        gInside[playerid] = -1;
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        new Float:x, Float:y;
        Bld_Step(gBld[b][bOutX], gBld[b][bOutY], gBld[b][bOutA], x, y);
        SetPlayerPos(playerid, x, y, gBld[b][bOutZ] + 0.3);
        SetPlayerFacingAngle(playerid, gBld[b][bOutA] + 180.0);
        SetCameraBehindPlayer(playerid);
        return 1;
    }
    return 0;
}
