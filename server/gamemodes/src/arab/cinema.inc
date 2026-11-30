/*
    Arab Island RP - /hud: cinematic camera for filming cars.

    /hud toggles it. The app hides everything on screen (chat, radar, buttons,
    speedometer, name tags) and shows a small panel (interfaces/cinema):
        on foot it starts in first person (the player's eyes), with a toggle;
        rotation 0-360, tilt -5..80 degrees, zoom (distance 2.5-30 m),
        automatic orbit on/off, hide the panel, exit.
    The panel sends "/cine <yaw> <tilt> <distance> <orbit 0/1>" and "/cine off".
    The camera looks at your car (or at you on foot) and moves smoothly
    (client-side interpolation), so it also follows a car that is driving.
*/

#if defined _arab_cinema_included
    #endinput
#endif
#define _arab_cinema_included

static bool:gCine[MAX_PLAYERS];
static bool:gCineOrbit[MAX_PLAYERS];
static bool:gCineFP[MAX_PLAYERS];        // first-person (on foot only)
static Float:gCineYaw[MAX_PLAYERS], Float:gCinePitch[MAX_PLAYERS], Float:gCineDist[MAX_PLAYERS];
static Float:gCineLast[MAX_PLAYERS][3];
static Float:gCineLook[MAX_PLAYERS][3];
static gCineTimer[MAX_PLAYERS];

static Cine_Target(playerid, &Float:x, &Float:y, &Float:z)
{
    new vid = GetPlayerVehicleID(playerid);
    if (vid) GetVehiclePos(vid, x, y, z);
    else GetPlayerPos(playerid, x, y, z);
    z += vid ? 0.5 : 0.7;
}

static Cine_Apply(playerid, time)
{
    new Float:tx, Float:ty, Float:tz;
    Cine_Target(playerid, tx, ty, tz);
    new Float:d = gCineDist[playerid], Float:p = gCinePitch[playerid], Float:y = gCineYaw[playerid];
    new Float:cx, Float:cy, Float:cz;
    if (gCineFP[playerid])
    {
        // the player's eyes: yaw = where he looks, tilt slider to the right = look down
        new Float:lp = 12.0 - p;
        new Float:dx = floatcos(lp, degrees) * floatsin(y, degrees);
        new Float:dy = floatcos(lp, degrees) * floatcos(y, degrees);
        new Float:dz = floatsin(lp, degrees);
        // (zoom is optical, done by the app: the eye stays at the head)
        cx = tx + dx * 0.22; cy = ty + dy * 0.22; cz = tz - 0.05;
        tx = cx + dx * 20.0; ty = cy + dy * 20.0; tz = cz + dz * 20.0;
        SetPlayerFacingAngle(playerid, 360.0 - y);
    }
    else
    {
        cx = tx + d * floatcos(p, degrees) * floatsin(y, degrees);
        cy = ty + d * floatcos(p, degrees) * floatcos(y, degrees);
        cz = tz + d * floatsin(p, degrees);
    }
    if (time <= 0 || gCineLast[playerid][0] == 0.0)
    {
        SetPlayerCameraPos(playerid, cx, cy, cz);
        SetPlayerCameraLookAt(playerid, tx, ty, tz, CAMERA_CUT);
    }
    else
    {
        InterpolateCameraPos(playerid, gCineLast[playerid][0], gCineLast[playerid][1], gCineLast[playerid][2], cx, cy, cz, time, CAMERA_MOVE);
        if (gCineFP[playerid])
            InterpolateCameraLookAt(playerid, gCineLook[playerid][0], gCineLook[playerid][1], gCineLook[playerid][2], tx, ty, tz, time, CAMERA_MOVE);
        else
            InterpolateCameraLookAt(playerid, tx, ty, tz, tx, ty, tz, time, CAMERA_MOVE);
    }
    gCineLook[playerid][0] = tx; gCineLook[playerid][1] = ty; gCineLook[playerid][2] = tz;
    gCineLast[playerid][0] = cx; gCineLast[playerid][1] = cy; gCineLast[playerid][2] = cz;
}

static Cine_Push(playerid)
{
    new msg[96];
    format(msg, sizeof msg, "#ARUI:cinema|yaw=%d,tilt=%d,dist=%d,orbit=%d,fp=%d,foot=%d",
        floatround(gCineYaw[playerid]), floatround(gCinePitch[playerid]), floatround(gCineDist[playerid] * 10.0), gCineOrbit[playerid] ? 1 : 0, gCineFP[playerid] ? 1 : 0, GetPlayerVehicleID(playerid) ? 0 : 1);
    SendClientMessage(playerid, -1, msg);
}

forward Cine_Tick(playerid);
public Cine_Tick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gCine[playerid]) return 0;
    if (gCineFP[playerid] && GetPlayerVehicleID(playerid))
    {
        gCineFP[playerid] = false;
        gCineDist[playerid] = 7.0;
        gCineLast[playerid][0] = 0.0;
        Cine_Apply(playerid, 0);
        Cine_Push(playerid);
        return 1;
    }
    if (gCineOrbit[playerid] && !gCineFP[playerid]) gCineYaw[playerid] = floatfract((gCineYaw[playerid] + 12.0) / 360.0) * 360.0;
    Cine_Apply(playerid, 1000);       // keeps following a moving car, smooth orbit
    return 1;
}

stock Cine_Stop(playerid)
{
    if (!gCine[playerid]) return;
    gCine[playerid] = false;
    gCineFP[playerid] = false;
    if (gCineTimer[playerid]) { KillTimer(gCineTimer[playerid]); gCineTimer[playerid] = 0; }
    if (IsPlayerConnected(playerid))
    {
        SetCameraBehindPlayer(playerid);
        SendClientMessage(playerid, -1, "#ARUI:close");
    }
}

static Cine_Start(playerid)
{
    if (GetPlayerState(playerid) == PLAYER_STATE_SPECTATING || Spawn_IsChoosing(playerid))
        return SendClientMessage(playerid, COLOR_GREY, "لا يمكن استخدام وضع التصوير الآن."), 1;
    new Float:a;
    new vid = GetPlayerVehicleID(playerid);
    if (vid) GetVehicleZAngle(vid, a); else GetPlayerFacingAngle(playerid, a);
    gCine[playerid] = true;
    gCineOrbit[playerid] = false;
    gCineFP[playerid] = (vid == 0);   // on foot: first-person view by default
    if (gCineFP[playerid]) gCineYaw[playerid] = floatfract((360.0 - a) / 360.0) * 360.0;   // where he faces
    else gCineYaw[playerid] = floatfract((180.0 - a + 35.0) / 360.0) * 360.0;   // front three-quarter view
    gCinePitch[playerid] = 12.0;
    gCineDist[playerid] = vid ? 7.0 : 30.0;   // first person: no zoom at start
    gCineLast[playerid][0] = 0.0;
    Cine_Apply(playerid, 0);
    Cine_Push(playerid);
    if (gCineTimer[playerid]) KillTimer(gCineTimer[playerid]);
    gCineTimer[playerid] = SetTimerEx("Cine_Tick", 1000, true, "i", playerid);
    return 1;
}

stock Cine_OnCommand(playerid, const cmd[], const params[])
{
    if (!strcmp(cmd, "/hud", true))
    {
        if (gCine[playerid]) Cine_Stop(playerid);
        else Cine_Start(playerid);
        return 1;
    }
    if (strcmp(cmd, "/cine", true)) return 0;
    if (!gCine[playerid]) return 1;
    if (!strcmp(params, "off", true)) { Cine_Stop(playerid); return 1; }
    new s[16];
    GetToken(params, 0, s, sizeof s); new Float:yaw = floatstr(s);
    GetToken(params, 1, s, sizeof s); new Float:tilt = floatstr(s);
    GetToken(params, 2, s, sizeof s); new Float:dist = floatstr(s);
    GetToken(params, 3, s, sizeof s); gCineOrbit[playerid] = strval(s) != 0;
    GetToken(params, 4, s, sizeof s);
    new bool:fp = (strval(s) != 0) && !GetPlayerVehicleID(playerid);
    if (fp != gCineFP[playerid]) { gCineFP[playerid] = fp; gCineLast[playerid][0] = 0.0; }
    if (fp) gCineOrbit[playerid] = false;
    if (tilt < -5.0) tilt = -5.0; else if (tilt > 80.0) tilt = 80.0;
    if (dist < 2.5) dist = 2.5; else if (dist > 30.0) dist = 30.0;
    gCineYaw[playerid] = floatfract(yaw / 360.0) * 360.0;
    gCinePitch[playerid] = tilt;
    gCineDist[playerid] = dist;
    Cine_Apply(playerid, gCineLast[playerid][0] == 0.0 ? 0 : 250);
    return 1;
}

stock Cine_OnDisconnect(playerid)
{
    if (gCineTimer[playerid]) { KillTimer(gCineTimer[playerid]); gCineTimer[playerid] = 0; }
    gCine[playerid] = false;
    gCineFP[playerid] = false;
}
