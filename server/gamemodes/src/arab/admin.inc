/*
    Arab Island RP - admin commands.
    Level 1+ = moderator, 3 = owner. Become owner the first time with
    /rcon login <password from config.json> and then /setadmin <your id> 3.
*/

#if defined _arab_admin_included
    #endinput
#endif
#define _arab_admin_included

stock bool:IsAdminLevel(playerid, level)
{
    return IsPlayerAdmin(playerid) || Player[playerid][pAdmin] >= level;
}

stock Admin_OnCommand(playerid, const cmd[], const params[])
{
    new msg[144];

    if (!strcmp(cmd, "/setadmin", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        new split = strfind(params, " ");
        if (params[0] == '\0' || split == -1)
            return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /setadmin [id] [0-3]"), 1;
        new target = strval(params), level = strval(params[split + 1]);
        if (!IsLogged(target)) return SendClientMessage(playerid, COLOR_GREY, "اللاعب مو موجود."), 1;
        if (level < 0 || level > 3) return SendClientMessage(playerid, COLOR_GREY, "المستوى من 0 إلى 3."), 1;
        SetAdminLevel(target, level);
        format(msg, sizeof msg, "صار %s أدمن مستوى %d.", GetRPName(target), level);
        SendAdminMessage(COLOR_YELLOW, msg);
        return 1;
    }

    if (!strcmp(cmd, "/givemoney", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        new split = strfind(params, " ");
        if (params[0] == '\0' || split == -1)
            return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /givemoney [id] [المبلغ]"), 1;
        new target = strval(params), amount = strval(params[split + 1]);
        if (!IsLogged(target)) return SendClientMessage(playerid, COLOR_GREY, "اللاعب مو موجود."), 1;
        GiveMoney(target, amount);
        SavePlayer(target);
        format(msg, sizeof msg, "عطيت %s مبلغ $%d.", GetRPName(target), amount);
        SendClientMessage(playerid, COLOR_GREEN, msg);
        return 1;
    }

    if (!strcmp(cmd, "/goto", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /goto [id]"), 1;
        new target = strval(params);
        if (!IsLogged(target)) return SendClientMessage(playerid, COLOR_GREY, "اللاعب مو موجود."), 1;
        new Float:x, Float:y, Float:z;
        GetPlayerPos(target, x, y, z);
        SetPlayerInterior(playerid, GetPlayerInterior(target));
        SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(target));
        SetPlayerPos(playerid, x + 1.0, y, z);
        return 1;
    }

    if (!strcmp(cmd, "/kick", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /kick [id] [السبب]"), 1;
        new target = strval(params);
        if (!IsValidPlayer(target)) return SendClientMessage(playerid, COLOR_GREY, "اللاعب مو موجود."), 1;
        new reason[96] = "بدون سبب";
        new split = strfind(params, " ");
        if (split != -1) strmid(reason, params, split + 1, strlen(params), sizeof reason);
        format(msg, sizeof msg, "الأدمن %s طرد %s. السبب: %s", GetRPName(playerid), GetRPName(target), reason);
        SendClientMessageToAll(COLOR_RED, msg);
        KickEx(target);
        return 1;
    }

    if (!strcmp(cmd, "/a", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /a [رسالة للأدمنية]"), 1;
        format(msg, sizeof msg, "[أدمن] %s: %s", GetRPName(playerid), params);
        SendAdminMessage(COLOR_YELLOW, msg);
        return 1;
    }

    if (!strcmp(cmd, "/veh", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /veh [موديل 400-611]"), 1;
        new model = strval(params);
        if (model < 400 || model > 611) return SendClientMessage(playerid, COLOR_GREY, "الموديل من 400 إلى 611."), 1;
        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        new vid = CreateVehicle(model, x + 3.0, y, z + 0.5, a, -1, -1, -1);
        if (vid != INVALID_VEHICLE_ID)
        {
            LinkVehicleToInterior(vid, GetPlayerInterior(playerid));
            SetVehicleVirtualWorld(vid, GetPlayerVirtualWorld(playerid));
        }
        return 1;
    }
    return 0;
}
