/*
    Arab Island RP - mod registry (vehicles and skins).

    How mods work in this project
    -----------------------------
    The Android client loads texdb/mods.img after the original archives, so a
    model inside mods.img REPLACES the original model with the same file name
    (for example premier.dff + premier.txd replace the Premier, model 426).

    To add a car later:
      1. put the .dff/.txd (named like the car you replace) into mods/vehicles/
      2. rebuild mods.img (tools/build-mods.ps1) and publish a release
      3. add one line to gModVehicles below so the server shows its new name

    Nothing here needs new code: the dealership, /veh etc. read this table.
*/

#if defined _arab_mods_included
    #endinput
#endif
#define _arab_mods_included

enum E_MOD_VEHICLE
{
    mvModel,            // GTA model id that the mod replaces
    mvName[32],         // name shown to players (Arabic or English)
    mvPrice
}

// Example entries. Change the names when you add the real mods.
new const gModVehicles[][E_MOD_VEHICLE] =
{
    {426, "Hyundai Elantra",    35000},     // replaces Premier
    {596, "Police Charger",     0},         // replaces Police LS
    {416, "Ambulance",          0},         // replaces Ambulance
    {560, "Sultan",             60000}
};

enum E_MOD_SKIN
{
    msSkin,
    msName[32]
}

new const gModSkins[][E_MOD_SKIN] =
{
    {280, "Police Officer"},
    {274, "Paramedic"}
};

stock GetModVehicleName(model, dest[], size)
{
    for (new i = 0; i < sizeof gModVehicles; i++)
    {
        if (gModVehicles[i][mvModel] == model)
        {
            dest[0] = '\0';
            strcat(dest, gModVehicles[i][mvName], size);
            return 1;
        }
    }
    format(dest, size, "Vehicle %d", model);
    return 0;
}
