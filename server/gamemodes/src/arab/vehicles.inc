/*
    Arab Island RP - test vehicles: /v and /dv.

    /v [model id | name]   spawns a test car in front of you and puts you in it
                           (e.g. /v 560  or  /v sultan). Your previous test car
                           is removed, so one player never has more than one.
    /dv                    removes your test car.

    Made for trying vehicle mods (mods/vehicles) and moving around while the
    server is in testing. When the server goes public, raise V_CMD_LEVEL to 1
    so only admins can spawn cars.
*/

#if defined _arab_vehicles_included
    #endinput
#endif
#define _arab_vehicles_included

#define V_CMD_LEVEL         1       // 0 = everyone (testing), 1+ = admins only

static gTestVehicle[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };

static const gVehicleNames[212][] = {
    "Landstalker","Bravura","Buffalo","Linerunner","Perennial","Sentinel","Dumper","Firetruck","Trashmaster","Stretch",
    "Manana","Infernus","Voodoo","Pony","Mule","Cheetah","Ambulance","Leviathan","Moonbeam","Esperanto",
    "Taxi","Washington","Bobcat","Mr Whoopee","BF Injection","Hunter","Premier","Enforcer","Securicar","Banshee",
    "Predator","Bus","Rhino","Barracks","Hotknife","Trailer","Previon","Coach","Cabbie","Stallion",
    "Rumpo","RC Bandit","Romero","Packer","Monster","Admiral","Squalo","Seasparrow","Pizzaboy","Tram",
    "Trailer 2","Turismo","Speeder","Reefer","Tropic","Flatbed","Yankee","Caddy","Solair","Berkley's RC Van",
    "Skimmer","PCJ-600","Faggio","Freeway","RC Baron","RC Raider","Glendale","Oceanic","Sanchez","Sparrow",
    "Patriot","Quad","Coastguard","Dinghy","Hermes","Sabre","Rustler","ZR-350","Walton","Regina",
    "Comet","BMX","Burrito","Camper","Marquis","Baggage","Dozer","Maverick","News Chopper","Rancher",
    "FBI Rancher","Virgo","Greenwood","Jetmax","Hotring","Sandking","Blista Compact","Police Maverick","Boxville","Benson",
    "Mesa","RC Goblin","Hotring Racer A","Hotring Racer B","Bloodring Banger","Rancher","Super GT","Elegant","Journey","Bike",
    "Mountain Bike","Beagle","Cropdust","Stunt","Tanker","Roadtrain","Nebula","Majestic","Buccaneer","Shamal",
    "Hydra","FCR-900","NRG-500","HPV1000","Cement Truck","Tow Truck","Fortune","Cadrona","FBI Truck","Willard",
    "Forklift","Tractor","Combine","Feltzer","Remington","Slamvan","Blade","Freight","Streak","Vortex",
    "Vincent","Bullet","Clover","Sadler","Firetruck LA","Hustler","Intruder","Primo","Cargobob","Tampa",
    "Sunrise","Merit","Utility","Nevada","Yosemite","Windsor","Monster A","Monster B","Uranus","Jester",
    "Sultan","Stratum","Elegy","Raindance","RC Tiger","Flash","Tahoma","Savanna","Bandito","Freight Flat",
    "Streak Carriage","Kart","Mower","Duneride","Sweeper","Broadway","Tornado","AT-400","DFT-30","Huntley",
    "Stafford","BF-400","Newsvan","Tug","Trailer 3","Emperor","Wayfarer","Euros","Hotdog","Club",
    "Freight Carriage","Trailer 3","Andromada","Dodo","RC Cam","Launch","Police LS","Police SF","Police LV","Police Ranger",
    "Picador","S.W.A.T.","Alpha","Phoenix","Glendale","Sadler","Luggage Trailer A","Luggage Trailer B","Stair Trailer","Boxville",
    "Farm Plow","Utility Trailer"
};

// Trains, trailers and RC toys either crash clients when spawned freely or are
// useless for testing, so /v refuses them.
static bool:IsBlockedTestModel(model)
{
    switch (model)
    {
        case 435, 441, 449, 450, 464, 465, 501, 537, 538, 564, 569, 570, 584, 590, 591, 594, 606, 607, 608, 610, 611:
            return true;
    }
    return false;
}

// Nice paint colours for a random spawn (GTA colour ids): black, white, greys, red,
// dark red, blue, dark blue, light blue, green, dark green, yellow, orange, brown, purple, silver.
static const gNiceColors[] = { 0, 1, 8, 11, 3, 43, 79, 125, 2, 86, 44, 6, 219, 30, 147, 12 };

stock Vehicles_RandomColor()
{
    return gNiceColors[random(sizeof gNiceColors)];
}

// "/v sultan 3 1": first word = model, then optional colours (0-255, or -1 random).
static Vehicles_SplitArgs(const params[], word[], wsize, &c1, &c2)
{
    new i = 0, n = 0;
    while (params[i] == ' ') i++;
    while (params[i] != '\0' && params[i] != ' ' && n < wsize - 1) word[n++] = params[i++];
    word[n] = '\0';
    c1 = -1; c2 = -1;
    while (params[i] == ' ') i++;
    if (params[i] == '\0') return 0;
    c1 = strval(params[i]);
    while (params[i] != '\0' && params[i] != ' ') i++;
    while (params[i] == ' ') i++;
    if (params[i] != '\0') c2 = strval(params[i]);
    return 1;
}

static FindVehicleModel(const text[])
{
    if (text[0] >= '0' && text[0] <= '9') return strval(text);
    for (new i = 0; i < sizeof gVehicleNames; i++)
    {
        if (strfind(gVehicleNames[i], text, true) != -1) return 400 + i;
    }
    return -1;
}

stock Vehicles_DestroyTest(playerid)
{
    if (gTestVehicle[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gTestVehicle[playerid]);
        gTestVehicle[playerid] = INVALID_VEHICLE_ID;
    }
}

stock Vehicles_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/v", true))
    {
        if (V_CMD_LEVEL > 0 && !IsAdminLevel(playerid, V_CMD_LEVEL)) return 0;
        if (params[0] == '\0')
            return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /v [الموديل أو الاسم] [لون1] [لون2]  مثال: /v sultan 1 0  (بدون لون = لون عشوائي)"), 1;
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER || GetPlayerState(playerid) == PLAYER_STATE_PASSENGER)
            return SendClientMessage(playerid, COLOR_GREY, "انزل من السيارة أولًا."), 1;

        new word[32], c1, c2;
        Vehicles_SplitArgs(params, word, sizeof word, c1, c2);
        new model = FindVehicleModel(word);
        if (model < 400 || model > 611)
            return SendClientMessage(playerid, COLOR_GREY, "لم يُعثر على السيارة. اكتب رقمًا من 400 إلى 611 أو جزءًا من الاسم."), 1;
        if (IsBlockedTestModel(model))
            return SendClientMessage(playerid, COLOR_GREY, "لا يصلح هذا الطراز للتجربة (قطار أو مقطورة أو لعبة)."), 1;

        Vehicles_DestroyTest(playerid);

        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        if (c1 < 0 || c1 > 255) c1 = Vehicles_RandomColor();
        if (c2 < 0 || c2 > 255) c2 = Vehicles_RandomColor();
        new vid = CreateVehicle(model, x, y, z + 0.5, a, c1, c2, -1);
        if (vid == INVALID_VEHICLE_ID)
            return SendClientMessage(playerid, COLOR_RED, "تعذّر إنزال السيارة، فقد بلغ الخادم الحد الأقصى."), 1;

        LinkVehicleToInterior(vid, GetPlayerInterior(playerid));
        SetVehicleVirtualWorld(vid, GetPlayerVirtualWorld(playerid));
        PutPlayerInVehicle(playerid, vid, 0);
        gTestVehicle[playerid] = vid;
        Keys_SetOwner(vid, playerid);

        new msg[160];
        format(msg, sizeof msg, "أُنزلت سيارة %s (%d) باللون %d/%d. /color لتغيير اللون، /dv لإزالتها.", gVehicleNames[model - 400], model, c1, c2);
        SendClientMessage(playerid, COLOR_GREEN, msg);
        return 1;
    }

    if (!strcmp(cmd, "/color", true) || !strcmp(cmd, "/colour", true))
    {
        new vid = GetPlayerVehicleID(playerid);
        if (!vid || GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
            return SendClientMessage(playerid, COLOR_GREY, "اركب السيارة كسائق أولًا."), 1;
        if (params[0] == '\0')
            return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /color [لون1 0-255] [لون2]  مثال: /color 1 0  (أو /color -1 للون عشوائي)"), 1;
        new str[48], word[2], c1, c2;
        format(str, sizeof str, "x %s", params);   // same splitter, dummy first word
        Vehicles_SplitArgs(str, word, sizeof word, c1, c2);
        if (c1 < 0 || c1 > 255) c1 = Vehicles_RandomColor();
        if (c2 < 0 || c2 > 255) c2 = Vehicles_RandomColor();
        ChangeVehicleColours(vid, c1, c2);
        new msg[64];
        format(msg, sizeof msg, "تم تغيير اللون إلى %d/%d.", c1, c2);
        SendClientMessage(playerid, COLOR_GREEN, msg);
        return 1;
    }

    if (!strcmp(cmd, "/dv", true))
    {
        if (gTestVehicle[playerid] == INVALID_VEHICLE_ID)
            return SendClientMessage(playerid, COLOR_GREY, "ليست لديك سيارة تجربة."), 1;
        Vehicles_DestroyTest(playerid);
        SendClientMessage(playerid, COLOR_GREY, "أُزيلت سيارة التجربة.");
        return 1;
    }
    return 0;
}
