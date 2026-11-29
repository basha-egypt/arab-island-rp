/*
    Arab Island RP - vehicle mods.

    How mods work in this project
    -----------------------------
    The Android client loads texdb/mods.img and points every model it contains
    at that archive, so a model inside mods.img REPLACES the original model
    with the same file name (for example admiral.dff + admiral.txd replace the
    Admiral, model 445).

    To add or rename a car:
      1. put the .dff/.txd (named like the car you replace) in mods/vehicles/
         (tools/optimize-car.py makes PC mods light enough for phones)
      2. add or edit its line in mods/vehicles/catalog.json (name, price)
      3. run tools/gen-catalog.py, rebuild mods.img (tools/pack-mods.ps1),
         rebuild the gamemode and publish a release.
    The dealership, parking and /v read catalog.inc, nothing else to change.
*/

#if defined _arab_mods_included
    #endinput
#endif
#define _arab_mods_included

#include "arab/catalog.inc"

stock GetModVehicleName(model, dest[], size)
{
    new idx = Catalog_FindModel(model);
    if (idx != -1)
    {
        dest[0] = '\0';
        strcat(dest, gCatalog[idx][ctName], size);
        return 1;
    }
    format(dest, size, "Vehicle %d", model);
    return 0;
}

// The tuk-tuk (cabbie mod) is always Egyptian orange, whatever colour was asked for.
#define TUKTUK_MODEL        438
#define TUKTUK_COLOR        6
stock Mods_FixColors(vehicleid)
{
    if (vehicleid != INVALID_VEHICLE_ID && GetVehicleModel(vehicleid) == TUKTUK_MODEL)
        ChangeVehicleColours(vehicleid, TUKTUK_COLOR, TUKTUK_COLOR);
}
