/*
    Arab Island RP - phone calls.

    Every account has a fixed 6-digit number (made from the account id, never
    changes, no table needed). Contacts and recent calls are kept by the app on
    the player's device; the server only connects the calls.

    App -> server (hidden commands from the phone screen):
        /call <number>     ring that number
        /pickup            answer the ringing call
        /hangup            decline / end the call
    Server -> app (never shown in chat):
        #ARPHONE:me|<number>
        #ARPHONE:ring|<number>|<Name_Name>       incoming call (app shows accept / decline)
        #ARPHONE:calling|<number>|<Name_Name>    we ring someone
        #ARPHONE:talk|<number>|<Name_Name>       connected
        #ARPHONE:end|<reason>                    hangup, declined, busy, off, noanswer, nonum, self
    While connected, what the player writes in chat reaches the other side
    ("[هاتف]"), and people standing around hear your side of the call.
*/

#if defined _arab_phone_included
    #endinput
#endif
#define _arab_phone_included

#define PHONE_RING_S        25
#define COLOR_PHONE         0xF5C542FF

static gCallWith[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static bool:gCallUp[MAX_PLAYERS];       // true = talking, false = ringing
static bool:gCallOut[MAX_PLAYERS];      // true = I called
static gRingTimer[MAX_PLAYERS];

// account id -> 6-digit number (7919 is prime and does not divide 900000: one number per id)
stock Phone_Number(playerid)
{
    return 100000 + (Player[playerid][pID] * 7919) % 900000;
}

static Phone_Find(number)
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && IsLogged(i) && Phone_Number(i) == number) return i;
    }
    return INVALID_PLAYER_ID;
}

static Phone_Send(playerid, const kind[], other)
{
    new line[80];
    if (other == INVALID_PLAYER_ID) format(line, sizeof line, "#ARPHONE:%s", kind);
    else format(line, sizeof line, "#ARPHONE:%s|%d|%s", kind, Phone_Number(other), GetName(other));
    SendClientMessage(playerid, -1, line);
}

static Phone_Hand(playerid, bool:on)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return;
    if (on) SetPlayerSpecialAction(playerid, SPECIAL_ACTION_USECELLPHONE);
    else if (GetPlayerSpecialAction(playerid) == SPECIAL_ACTION_USECELLPHONE)
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_STOPUSECELLPHONE);
}

static Phone_Clear(playerid)
{
    if (gRingTimer[playerid]) { KillTimer(gRingTimer[playerid]); gRingTimer[playerid] = 0; }
    gCallWith[playerid] = INVALID_PLAYER_ID;
    gCallUp[playerid] = false;
    gCallOut[playerid] = false;
}

// ends the call on both sides; reason goes to the other side, "hangup" to me
static Phone_End(playerid, const reasonOther[])
{
    new other = gCallWith[playerid];
    Phone_Clear(playerid);
    if (IsPlayerConnected(playerid))
    {
        Phone_Hand(playerid, false);
        SendClientMessage(playerid, -1, "#ARPHONE:end|hangup");
    }
    if (other != INVALID_PLAYER_ID && IsPlayerConnected(other) && gCallWith[other] == playerid)
    {
        Phone_Clear(other);
        Phone_Hand(other, false);
        new line[40];
        format(line, sizeof line, "#ARPHONE:end|%s", reasonOther);
        SendClientMessage(other, -1, line);
    }
}

forward Phone_RingTimeout(playerid);
public Phone_RingTimeout(playerid)
{
    gRingTimer[playerid] = 0;
    if (!IsPlayerConnected(playerid) || gCallWith[playerid] == INVALID_PLAYER_ID || gCallUp[playerid]) return 0;
    // playerid is the caller: the other side did not answer
    new other = gCallWith[playerid];
    Phone_Clear(playerid);
    Phone_Hand(playerid, false);
    SendClientMessage(playerid, -1, "#ARPHONE:end|noanswer");
    if (other != INVALID_PLAYER_ID && IsPlayerConnected(other) && gCallWith[other] == playerid)
    {
        Phone_Clear(other);
        SendClientMessage(other, -1, "#ARPHONE:end|missed");
    }
    return 1;
}

stock Phone_OnSpawn(playerid)
{
    new line[32];
    format(line, sizeof line, "#ARPHONE:me|%d", Phone_Number(playerid));
    SendClientMessage(playerid, -1, line);
}

stock Phone_OnDisconnect(playerid)
{
    if (gCallWith[playerid] != INVALID_PLAYER_ID) Phone_End(playerid, "hangup");
    Phone_Clear(playerid);
}

stock bool:Phone_InCall(playerid) return gCallWith[playerid] != INVALID_PLAYER_ID && gCallUp[playerid];

// chat while talking: the other side hears it, people around hear your side
stock Phone_OnText(playerid, const text[])
{
    if (!Phone_InCall(playerid)) return 0;
    new other = gCallWith[playerid], msg[144];
    format(msg, sizeof msg, "[هاتف] %s: %s", GetRPName(playerid), text);
    SendClientMessage(other, COLOR_PHONE, msg);
    format(msg, sizeof msg, "%s يقول (في الهاتف): %s", GetRPName(playerid), text);
    ProxMessage(playerid, CHAT_RANGE, COLOR_WHITE, msg);
    return 1;
}

stock Phone_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/mynumber", true) || !strcmp(cmd, "/number", true))
    {
        new msg[64];
        format(msg, sizeof msg, "رقم هاتفك: %d", Phone_Number(playerid));
        SendClientMessage(playerid, COLOR_PHONE, msg);
        Phone_OnSpawn(playerid);
        return 1;
    }
    if (!strcmp(cmd, "/call", true))
    {
        if (gCallWith[playerid] != INVALID_PLAYER_ID)
            return SendClientMessage(playerid, COLOR_GREY, "أنت في مكالمة الآن. أنهِها أولًا."), 1;
        new number = strval(params);
        if (number < 100000 || number > 999999) return SendClientMessage(playerid, -1, "#ARPHONE:end|nonum"), 1;
        if (number == Phone_Number(playerid)) return SendClientMessage(playerid, -1, "#ARPHONE:end|self"), 1;
        new target = Phone_Find(number);
        if (target == INVALID_PLAYER_ID)
        {
            new line[40];
            format(line, sizeof line, "#ARPHONE:end|off");
            return SendClientMessage(playerid, -1, line), 1;
        }
        if (gCallWith[target] != INVALID_PLAYER_ID) return SendClientMessage(playerid, -1, "#ARPHONE:end|busy"), 1;

        gCallWith[playerid] = target; gCallOut[playerid] = true; gCallUp[playerid] = false;
        gCallWith[target] = playerid; gCallOut[target] = false; gCallUp[target] = false;
        Phone_Send(playerid, "calling", target);
        Phone_Send(target, "ring", playerid);
        Phone_Hand(playerid, true);
        new msg[96];
        format(msg, sizeof msg, "* يرنّ هاتف %s.", GetRPName(target));
        ProxMessage(target, CHAT_RANGE, COLOR_ME, msg);
        gRingTimer[playerid] = SetTimerEx("Phone_RingTimeout", PHONE_RING_S * 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmd, "/pickup", true) || !strcmp(cmd, "/p", true))
    {
        new caller = gCallWith[playerid];
        if (caller == INVALID_PLAYER_ID || gCallUp[playerid] || gCallOut[playerid])
            return SendClientMessage(playerid, COLOR_GREY, "لا توجد مكالمة واردة."), 1;
        if (gRingTimer[caller]) { KillTimer(gRingTimer[caller]); gRingTimer[caller] = 0; }
        gCallUp[playerid] = true; gCallUp[caller] = true;
        Phone_Send(playerid, "talk", caller);
        Phone_Send(caller, "talk", playerid);
        Phone_Hand(playerid, true);
        SendClientMessage(playerid, COLOR_PHONE, "تم الاتصال. اكتب في الشات ليصل كلامك. أنهِ المكالمة من الهاتف.");
        SendClientMessage(caller, COLOR_PHONE, "تم الرد. اكتب في الشات ليصل كلامك. أنهِ المكالمة من الهاتف.");
        return 1;
    }
    if (!strcmp(cmd, "/hangup", true) || !strcmp(cmd, "/h", true))
    {
        if (gCallWith[playerid] == INVALID_PLAYER_ID) { SendClientMessage(playerid, -1, "#ARPHONE:end|hangup"); return 1; }
        // declining a ringing call tells the caller "declined"
        Phone_End(playerid, (!gCallUp[playerid] && !gCallOut[playerid]) ? "declined" : "hangup");
        return 1;
    }
    return 0;
}
