/*
    Arab Island RP - one-tap places: stand at a place and the big action button
    shows ("#ARACT:<key>"); tapping it ("/act") opens that place. No commands
    to type: dealership, parkings, driving school, delivery depot.
    The cargo job (job_cargo.inc) keeps its own keys and calls Places_* when idle.
*/

#if defined _arab_places_included
    #endinput
#endif
#define _arab_places_included

#define PLACE_RANGE     3.0


enum { PLACE_NONE, PLACE_DEALER, PLACE_PARKING, PLACE_LICENSE, PLACE_DELIVERY, PLACE_ENTER, PLACE_EXIT, PLACE_COUNTER }
static const gPlaceKey[][] = { "", "dealer", "parking", "license", "delivery", "enter", "exit", "shop" };

static Places_Find(playerid)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return PLACE_NONE;
    // buildings first (interiors.inc): door outside, door inside, counter
    switch (Interiors_Find(playerid))
    {
        case 1: return PLACE_ENTER;
        case 2: return PLACE_EXIT;
        case 3: return PLACE_COUNTER;
    }
    if (GetPlayerVirtualWorld(playerid) != 0) return PLACE_NONE;
    if (IsPlayerInRangeOfPoint(playerid, PLACE_RANGE, DEALER_X, DEALER_Y, DEALER_Z)) return PLACE_DEALER;
    if (Parking_Near(playerid, PLACE_RANGE) != -1) return PLACE_PARKING;
    if (IsPlayerInRangeOfPoint(playerid, PLACE_RANGE, LIC_X, LIC_Y, LIC_Z) && !License_Has(playerid) && !License_InTest(playerid)) return PLACE_LICENSE;
    if (IsPlayerInRangeOfPoint(playerid, PLACE_RANGE, DEPOT_X, DEPOT_Y, DEPOT_Z)) return PLACE_DELIVERY;
    return PLACE_NONE;
}

// shows (or hides) the button for the place the player stands at
stock Places_Check(playerid)
{
    Act_Set(playerid, gPlaceKey[Places_Find(playerid)]);
}

// "/act" while no job action is shown
stock Places_Act(playerid)
{
    switch (Places_Find(playerid))
    {
        case PLACE_DEALER: Dealer_TryEnter(playerid);
        case PLACE_PARKING: Parking_OpenNear(playerid);
        case PLACE_LICENSE: License_Start(playerid);
        case PLACE_DELIVERY: Delivery_Menu(playerid);
        case PLACE_ENTER, PLACE_EXIT, PLACE_COUNTER: Interiors_Act(playerid);
    }
    return 1;
}
