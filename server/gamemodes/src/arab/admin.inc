/*
    Arab Island RP - admins.

    Levels: 1 = moderator, 2 = admin, 3 = owner. The first owner: /rcon login
    <password from config.json>, then /setadmin <your id> 3.

    /aduty    on duty: admin skin (165, the "Anonymous" mod), red name, the
              label "مشرف إداري" over the head, full health, and a tap on the
              map moves you there. /aduty again goes back to normal.
    /apanel   the admin panel (interfaces/admin): players list with buttons
              (go to, bring, watch, freeze, heal, jail, kick, ban ...), places,
              tools. Every button only sends one of the commands below, so the
              server checks the admin level of each action.
    /ahelp    all admin commands.

    Bans are kept in the "bans" table (name + device serial), jail minutes and
    mutes in the accounts table, so they survive a reconnect.
*/

#if defined _arab_admin_included
    #endinput
#endif
#define _arab_admin_included

#define ADMIN_SKIN          165
#define ADMIN_COLOR         0xFF2A2AFF
#define PLAYER_COLOR        0xFFFFFFFF
#define DIALOG_AHELP        140
#define JAIL_X              264.6
#define JAIL_Y              77.5
#define JAIL_Z              1001.04
#define JAIL_INT            6
#define JAIL_OUT_X          -138.5      // police HQ (map v15), Giza
#define JAIL_OUT_Y          841.0
#define JAIL_OUT_Z          8.0

static Text3D:gDutyLabel[MAX_PLAYERS] = { INVALID_3DTEXT_ID, ... };
static gSpecTarget[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static Float:gSpecBack[MAX_PLAYERS][4];
static gSpecBackInt[MAX_PLAYERS], gSpecBackVW[MAX_PLAYERS];
static gAdminVeh[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };
static gStressCars[40] = { INVALID_VEHICLE_ID, ... };

stock bool:IsAdminLevel(playerid, level)
{
    return IsPlayerAdmin(playerid) || Player[playerid][pAdmin] >= level;
}

static Admin_Log(playerid, const text[])
{
    new msg[144];
    format(msg, sizeof msg, "[إدارة] %s: %s", GetRPName(playerid), text);
    SendAdminMessage(COLOR_YELLOW, msg);
    printf("[admin] %s: %s", GetName(playerid), text);
}

static bool:Admin_Target(playerid, const params[], &target)
{
    new tok[MAX_PLAYER_NAME + 1];
    GetToken(params, 0, tok, sizeof tok);
    target = FindPlayer(tok);
    if (target == INVALID_PLAYER_ID || !IsLogged(target))
    {
        SendClientMessage(playerid, COLOR_GREY, "اللاعب غير موجود (اكتب رقمه أو جزءًا من اسمه).");
        return false;
    }
    return true;
}

// ------------------------------------------------------------------ duty

stock Admin_SetDuty(playerid, bool:on)
{
    Player[playerid][pAduty] = on;
    if (on)
    {
        SetPlayerSkin(playerid, ADMIN_SKIN);
        SetPlayerColor(playerid, ADMIN_COLOR);
        SetPlayerHealth(playerid, 100.0);
        if (gDutyLabel[playerid] == INVALID_3DTEXT_ID)
        {
            gDutyLabel[playerid] = Create3DTextLabel("{FF2A2A}مشرف إداري", ADMIN_COLOR, 0.0, 0.0, 0.0, 25.0, 0, true);
            Attach3DTextLabelToPlayer(gDutyLabel[playerid], playerid, 0.0, 0.0, 0.45);
        }
        SendClientMessage(playerid, ADMIN_COLOR, "دخلت الخدمة الإدارية. اضغط على أي مكان في الخريطة للانتقال إليه. /apanel للوحة المشرف.");
    }
    else
    {
        SetPlayerSkin(playerid, Player[playerid][pSkin]);
        SetPlayerColor(playerid, PLAYER_COLOR);
        if (gDutyLabel[playerid] != INVALID_3DTEXT_ID)
        {
            Delete3DTextLabel(gDutyLabel[playerid]);
            gDutyLabel[playerid] = INVALID_3DTEXT_ID;
        }
        SendClientMessage(playerid, COLOR_GREY, "خرجت من الخدمة الإدارية.");
    }
}

// ------------------------------------------------------------------ jail

stock Admin_PutInJail(playerid)
{
    if (IsPlayerInAnyVehicle(playerid)) RemovePlayerFromVehicle(playerid);
    SetPlayerInterior(playerid, JAIL_INT);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JAIL_X, JAIL_Y, JAIL_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    SetCameraBehindPlayer(playerid);
}

static Admin_Release(playerid)
{
    Player[playerid][pJailMinutes] = 0;
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JAIL_OUT_X, JAIL_OUT_Y, JAIL_OUT_Z);
    SetCameraBehindPlayer(playerid);
    SendClientMessage(playerid, COLOR_GREEN, "انتهت مدة السجن الإداري. التزم بالقوانين.");
    SavePlayer(playerid);
}

forward Admin_MinuteTick();
public Admin_MinuteTick()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i) || Player[i][pJailMinutes] <= 0) continue;
        if (--Player[i][pJailMinutes] <= 0) Admin_Release(i);
        else if (GetPlayerInterior(i) != JAIL_INT && !Spawn_IsChoosing(i)) Admin_PutInJail(i);
    }
    return 1;
}

stock Admin_Init()
{
    SetTimer("Admin_MinuteTick", 60000, true);
}

// scriptfiles/owner.txt: one account name per line that is always an owner (level 3),
// so the server owner never needs RCON on the host. The file stays on the server only.
stock Admin_CheckOwner(playerid)
{
    new File:f = fopen("owner.txt", io_read);
    if (!f) return;
    new line[64], name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof name);
    while (fread(f, line))
    {
        for (new i = strlen(line) - 1; i >= 0 && (line[i] == '\r' || line[i] == '\n' || line[i] == ' '); i--) line[i] = '\0';
        if (line[0] != '\0' && !strcmp(line, name, true))
        {
            if (Player[playerid][pAdmin] < 3) SetAdminLevel(playerid, 3);
            break;
        }
    }
    fclose(f);
}

// players list button for everyone, admin panel button for admins (the app draws them)
stock Admin_SendTools(playerid)
{
    new t[24];
    format(t, sizeof t, "#ARTOOLS:%d", Player[playerid][pAdmin]);
    SendClientMessage(playerid, -1, t);
}

// OnPlayerSpawn: a jailed player always comes back to the cell
stock Admin_OnSpawn(playerid)
{
    Admin_SendTools(playerid);
    if (Player[playerid][pJailMinutes] > 0)
    {
        Admin_PutInJail(playerid);
        new msg[96];
        format(msg, sizeof msg, "أنت في السجن الإداري. المتبقي: %d دقيقة.", Player[playerid][pJailMinutes]);
        SendClientMessage(playerid, COLOR_RED, msg);
    }
    if (Player[playerid][pAduty]) Admin_SetDuty(playerid, true);
    else SetPlayerColor(playerid, PLAYER_COLOR);
    if (gSpecTarget[playerid] != INVALID_PLAYER_ID)
    {
        gSpecTarget[playerid] = INVALID_PLAYER_ID;
        SetPlayerInterior(playerid, gSpecBackInt[playerid]);
        SetPlayerVirtualWorld(playerid, gSpecBackVW[playerid]);
        SetPlayerPos(playerid, gSpecBack[playerid][0], gSpecBack[playerid][1], gSpecBack[playerid][2]);
        SetPlayerFacingAngle(playerid, gSpecBack[playerid][3]);
    }
}

// ------------------------------------------------------------------ bans

// returns true (and kicks) when this player is banned
stock bool:Admin_CheckBan(playerid)
{
    new serial[64], query[256];
    gpci(playerid, serial, sizeof serial);
    for (new i = 0; serial[i] != '\0'; i++)
    {
        new c = serial[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) { serial[i] = '\0'; break; }
    }
    format(query, sizeof query,
        "SELECT reason, until FROM bans WHERE (name='%s' OR (serial<>'' AND serial='%s')) AND (until=0 OR until>%d) LIMIT 1",
        GetName(playerid), serial, gettime());
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r == DBResult:0) return false;
    new bool:banned = DB_GetRowCount(r) > 0, reason[96], until = 0;
    if (banned) { DB_GetFieldString(r, 0, reason, sizeof reason); until = DB_GetFieldInt(r, 1); }
    DB_FreeResultSet(r);
    if (!banned) return false;

    new msg[144];
    if (until == 0) format(msg, sizeof msg, "أنت محظور من الخادم نهائيًا. السبب: %s", reason);
    else format(msg, sizeof msg, "أنت محظور من الخادم لمدة %d ساعة أخرى. السبب: %s", (until - gettime()) / 3600 + 1, reason);
    SendClientMessage(playerid, COLOR_RED, msg);
    KickEx(playerid);
    return true;
}

static Admin_Ban(playerid, target, days, const reason[])
{
    new serial[64], query[400], safe[96];
    gpci(target, serial, sizeof serial);
    for (new i = 0; serial[i] != '\0'; i++)
    {
        new c = serial[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) { serial[i] = '\0'; break; }
    }
    // keep the reason SQL safe: no quotes
    for (new i = 0, j = 0; reason[i] != '\0' && j < sizeof safe - 1; i++)
    {
        if (reason[i] == '\'' || reason[i] == '"' || reason[i] == '\\') continue;
        safe[j++] = reason[i]; safe[j] = '\0';
    }
    format(query, sizeof query,
        "INSERT INTO bans (name, serial, reason, admin, until, made) VALUES ('%s', '%s', '%s', '%s', %d, %d)",
        GetName(target), serial, safe, GetName(playerid), days > 0 ? gettime() + days * 86400 : 0, gettime());
    DBExec(query);
    new msg[144];
    if (days > 0) format(msg, sizeof msg, "حظر المشرف %s اللاعب %s لمدة %d يوم. السبب: %s", GetRPName(playerid), GetRPName(target), days, safe);
    else format(msg, sizeof msg, "حظر المشرف %s اللاعب %s نهائيًا. السبب: %s", GetRPName(playerid), GetRPName(target), safe);
    SendClientMessageToAll(COLOR_RED, msg);
    KickEx(target);
}

// ------------------------------------------------------------------ spectate

static Admin_Spec(playerid, target)
{
    if (gSpecTarget[playerid] == INVALID_PLAYER_ID)
    {
        GetPlayerPos(playerid, gSpecBack[playerid][0], gSpecBack[playerid][1], gSpecBack[playerid][2]);
        GetPlayerFacingAngle(playerid, gSpecBack[playerid][3]);
        gSpecBackInt[playerid] = GetPlayerInterior(playerid);
        gSpecBackVW[playerid] = GetPlayerVirtualWorld(playerid);
    }
    gSpecTarget[playerid] = target;
    TogglePlayerSpectating(playerid, true);
    SetPlayerInterior(playerid, GetPlayerInterior(target));
    SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(target));
    if (IsPlayerInAnyVehicle(target)) PlayerSpectateVehicle(playerid, GetPlayerVehicleID(target));
    else PlayerSpectatePlayer(playerid, target);
}

static Admin_SpecOff(playerid)
{
    if (gSpecTarget[playerid] == INVALID_PLAYER_ID) return 0;
    SetSpawnInfo(playerid, NO_TEAM, Player[playerid][pSkin], gSpecBack[playerid][0], gSpecBack[playerid][1], gSpecBack[playerid][2],
        gSpecBack[playerid][3], WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, false);   // -> OnPlayerSpawn puts the admin back (Admin_OnSpawn)
    return 1;
}

// ------------------------------------------------------------------ map teleport

stock Admin_OnClickMap(playerid, Float:x, Float:y, Float:z)
{
    if (!Player[playerid][pAduty] || !IsAdminLevel(playerid, 1)) return 0;
    if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        new vid = GetPlayerVehicleID(playerid);
        SetVehiclePos(vid, x, y, z + 1.5);
        LinkVehicleToInterior(vid, 0);
        SetPlayerInterior(playerid, 0);
    }
    else
    {
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPosFindZ(playerid, x, y, z + 2.0);
    }
    SendClientMessage(playerid, ADMIN_COLOR, "انتقلت إلى المكان المحدد في الخريطة.");
    return 1;
}

// ------------------------------------------------------------------ panel

stock Admin_SendPanel(playerid)
{
    new used, total, msg[144];
    Beta_Stats(used, total);
    format(msg, sizeof msg, "#ARUI:admin|reset=1,lvl=%d,duty=%d,me=%d,beta=%d/%d", Player[playerid][pAdmin], Player[playerid][pAduty] ? 1 : 0, playerid, used, total);
    SendClientMessage(playerid, -1, msg);
    msg = "#ARUI:admin|add=";
    new part[64], count = 0;
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i)) continue;
        format(part, sizeof part, "%d:%s:%d:%d:%d:%d;", i, GetName(i), Player[i][pLevel], GetPlayerPing(i),
            Player[i][pAdmin], (Player[i][pJailMinutes] > 0 ? 1 : 0) | (Player[i][pFrozen] ? 2 : 0) | (Player[i][pMutedUntil] > gettime() ? 4 : 0));
        if (strlen(msg) + strlen(part) >= 140)
        {
            SendClientMessage(playerid, -1, msg);
            msg = "#ARUI:admin|add=";
        }
        strcat(msg, part);
        count++;
    }
    if (count) SendClientMessage(playerid, -1, msg);
}

static Admin_Help(playerid)
{
    new body[1400];
    strcat(body, "{FFD24D}المستوى 1 (مشرف):{FFFFFF}\n");
    strcat(body, "/aduty  الدخول والخروج من الخدمة\n/apanel  لوحة المشرف بالأزرار\n/a [رسالة]  دردشة المشرفين\n");
    strcat(body, "/goto [لاعب]  /gethere [لاعب]  /spec [لاعب]  /specoff\n");
    strcat(body, "/freeze [لاعب]  /unfreeze [لاعب]  /heal [لاعب]  /slap [لاعب]\n");
    strcat(body, "/mute [لاعب] [دقائق]  /unmute [لاعب]  /kick [لاعب] [السبب]\n");
    strcat(body, "/jail [لاعب] [دقائق] [السبب]  /unjail [لاعب]  /admins  /tpl [مكان]\n\n");
    strcat(body, "{FFD24D}المستوى 2 (إداري):{FFFFFF}\n");
    strcat(body, "/ban [لاعب] [أيام، 0 = نهائي] [السبب]  /unban [الاسم]\n");
    strcat(body, "/veh [موديل]  /dveh  /fix  /ann [إعلان]\n/settime [0-23]  /setweather [رقم]  /setskin [لاعب] [سكن]\n\n");
    strcat(body, "{FFD24D}المستوى 3 (المالك):{FFFFFF}\n");
    strcat(body, "/setadmin [لاعب] [0-3]  /givemoney [لاعب] [مبلغ]  /setmoney [لاعب] [مبلغ]\n");
    strcat(body, "/setlevel [لاعب] [مستوى]  /betakeys  /resetkey [الكود]");
    ShowPlayerDialog(playerid, DIALOG_AHELP, DIALOG_STYLE_MSGBOX, "أوامر الإدارة", body, "إغلاق", "");
}

// ------------------------------------------------------------------ commands

stock Admin_OnCommand(playerid, const cmd[], const params[])
{
    new msg[144], target, tok[32], rest[100];

    // ---------- level 1 ----------
    if (!strcmp(cmd, "/aduty", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        Admin_SetDuty(playerid, !Player[playerid][pAduty]);
        format(msg, sizeof msg, "%s الخدمة الإدارية.", Player[playerid][pAduty] ? "دخل" : "خرج من");
        Admin_Log(playerid, msg);
        return 1;
    }
    if (!strcmp(cmd, "/ahelp", true)) { if (!IsAdminLevel(playerid, 1)) return 0; Admin_Help(playerid); return 1; }
    if (!strcmp(cmd, "/apanel", true)) { if (!IsAdminLevel(playerid, 1)) return 0; Admin_SendPanel(playerid); return 1; }

    if (!strcmp(cmd, "/a", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /a [رسالة للمشرفين]"), 1;
        format(msg, sizeof msg, "[مشرفون] %s: %s", GetRPName(playerid), params);
        SendAdminMessage(COLOR_YELLOW, msg);
        return 1;
    }

    if (!strcmp(cmd, "/admins", true))
    {
        SendClientMessage(playerid, COLOR_YELLOW, "المشرفون المتصلون:");
        new n = 0;
        for (new i = 0; i < MAX_PLAYERS; i++)
        {
            if (!IsLogged(i) || Player[i][pAdmin] < 1) continue;
            format(msg, sizeof msg, "  %s (المستوى %d)%s", GetRPName(i), Player[i][pAdmin], Player[i][pAduty] ? " - في الخدمة" : "");
            SendClientMessage(playerid, COLOR_WHITE, msg);
            n++;
        }
        if (!n) SendClientMessage(playerid, COLOR_GREY, "  لا يوجد مشرف متصل الآن. استخدم /report.");
        return 1;
    }

    if (!strcmp(cmd, "/goto", true) || !strcmp(cmd, "/gethere", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        new bool:bring = !strcmp(cmd, "/gethere", true);
        new from = bring ? playerid : target, mover = bring ? target : playerid;
        new Float:x, Float:y, Float:z;
        GetPlayerPos(from, x, y, z);
        SetPlayerInterior(mover, GetPlayerInterior(from));
        SetPlayerVirtualWorld(mover, GetPlayerVirtualWorld(from));
        if (GetPlayerState(mover) == PLAYER_STATE_DRIVER) SetVehiclePos(GetPlayerVehicleID(mover), x + 2.5, y, z + 0.5);
        else SetPlayerPos(mover, x + 1.2, y, z + 0.3);
        format(msg, sizeof msg, bring ? "سحب %s إليه." : "انتقل إلى %s.", GetRPName(target));
        Admin_Log(playerid, msg);
        if (bring) SendClientMessage(target, ADMIN_COLOR, "نقلك أحد المشرفين.");
        return 1;
    }

    if (!strcmp(cmd, "/spec", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        if (target == playerid) return SendClientMessage(playerid, COLOR_GREY, "لا يمكنك مراقبة نفسك."), 1;
        Admin_Spec(playerid, target);
        SendClientMessage(playerid, ADMIN_COLOR, "تراقب اللاعب الآن. اكتب /specoff للعودة.");
        return 1;
    }
    if (!strcmp(cmd, "/specoff", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_SpecOff(playerid)) SendClientMessage(playerid, COLOR_GREY, "لست تراقب أحدًا.");
        return 1;
    }

    if (!strcmp(cmd, "/freeze", true) || !strcmp(cmd, "/unfreeze", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        new bool:fr = !strcmp(cmd, "/freeze", true);
        Player[target][pFrozen] = fr;
        TogglePlayerControllable(target, !fr);
        SendClientMessage(target, ADMIN_COLOR, fr ? "جمّدك أحد المشرفين." : "فك المشرف التجميد عنك.");
        format(msg, sizeof msg, fr ? "جمّد %s." : "فك تجميد %s.", GetRPName(target));
        Admin_Log(playerid, msg);
        return 1;
    }

    if (!strcmp(cmd, "/heal", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (params[0] == '\0') target = playerid;
        else if (!Admin_Target(playerid, params, target)) return 1;
        SetPlayerHealth(target, 100.0);
        Hud_AddNeed(target, 0, 100); Hud_AddNeed(target, 1, 100);
        format(msg, sizeof msg, "عالج %s.", GetRPName(target));
        Admin_Log(playerid, msg);
        return 1;
    }

    if (!strcmp(cmd, "/slap", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        new Float:x, Float:y, Float:z, Float:hp;
        GetPlayerPos(target, x, y, z);
        SetPlayerPos(target, x, y, z + 4.0);
        GetPlayerHealth(target, hp);
        if (hp > 10.0) SetPlayerHealth(target, hp - 5.0);
        PlayerPlaySound(target, 1130, 0.0, 0.0, 0.0);
        format(msg, sizeof msg, "صفع %s.", GetRPName(target));
        Admin_Log(playerid, msg);
        return 1;
    }

    if (!strcmp(cmd, "/mute", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new mins = strval(tok);
        if (mins <= 0 || mins > 1440) mins = 10;
        Player[target][pMutedUntil] = gettime() + mins * 60;
        format(msg, sizeof msg, "كتمك المشرف %s لمدة %d دقيقة.", GetRPName(playerid), mins);
        SendClientMessage(target, COLOR_RED, msg);
        format(msg, sizeof msg, "كتم %s لمدة %d دقيقة.", GetRPName(target), mins);
        Admin_Log(playerid, msg);
        SavePlayer(target);
        return 1;
    }
    if (!strcmp(cmd, "/unmute", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        Player[target][pMutedUntil] = 0;
        SendClientMessage(target, COLOR_GREEN, "فك المشرف الكتم عنك.");
        format(msg, sizeof msg, "فك الكتم عن %s.", GetRPName(target));
        Admin_Log(playerid, msg);
        SavePlayer(target);
        return 1;
    }

    if (!strcmp(cmd, "/kick", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        if (Player[target][pAdmin] > Player[playerid][pAdmin]) return SendClientMessage(playerid, COLOR_GREY, "لا يمكنك طرد مشرف أعلى منك."), 1;
        GetRest(params, 1, rest, sizeof rest);
        if (rest[0] == '\0') rest = "بدون سبب";
        format(msg, sizeof msg, "طرد المشرف %s اللاعب %s. السبب: %s", GetRPName(playerid), GetRPName(target), rest);
        SendClientMessageToAll(COLOR_RED, msg);
        KickEx(target);
        return 1;
    }

    if (!strcmp(cmd, "/jail", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new mins = strval(tok);
        if (mins <= 0 || mins > 600) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /jail [لاعب] [دقائق 1-600] [السبب]"), 1;
        GetRest(params, 2, rest, sizeof rest);
        if (rest[0] == '\0') rest = "مخالفة القوانين";
        Player[target][pJailMinutes] = mins;
        Admin_PutInJail(target);
        SavePlayer(target);
        format(msg, sizeof msg, "سجن المشرف %s اللاعب %s لمدة %d دقيقة. السبب: %s", GetRPName(playerid), GetRPName(target), mins, rest);
        SendClientMessageToAll(COLOR_RED, msg);
        return 1;
    }
    if (!strcmp(cmd, "/unjail", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        if (Player[target][pJailMinutes] <= 0) return SendClientMessage(playerid, COLOR_GREY, "هذا اللاعب ليس في السجن."), 1;
        Admin_Release(target);
        format(msg, sizeof msg, "أخرج %s من السجن.", GetRPName(target));
        Admin_Log(playerid, msg);
        return 1;
    }

    // /tpl dealer | cargo | license | station | lspd | hospital
    if (!strcmp(cmd, "/tpl", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        new Float:x, Float:y, Float:z;
        if (!strcmp(params, "dealer", true))        { x = DEALER_X; y = DEALER_Y - 2.0; z = DEALER_Z; }
        else if (!strcmp(params, "cargo", true))    { x = CARGO_X; y = CARGO_Y - 2.0; z = CARGO_Z; }
        else if (!strcmp(params, "license", true))  { x = LIC_X; y = LIC_Y + 2.0; z = LIC_Z; }
        else if (!strcmp(params, "station", true))  { x = SPAWN_X; y = SPAWN_Y; z = SPAWN_Z; }
        else if (!strcmp(params, "lspd", true))     { x = JAIL_OUT_X; y = JAIL_OUT_Y; z = JAIL_OUT_Z; }
        else if (!strcmp(params, "hospital", true)) { x = -411.0; y = 880.0; z = 14.3; }
        else if (!strcmp(params, "maint", true))    { x = -385.0; y = 409.0; z = 13.5; }
        else return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /tpl dealer | cargo | license | station | lspd | hospital | maint"), 1;
        if (IsPlayerInAnyVehicle(playerid)) RemovePlayerFromVehicle(playerid);
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPos(playerid, x, y, z + 0.5);
        return 1;
    }

    // ---------- level 2 ----------
    if (!strcmp(cmd, "/gotopos", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new sx[16], sy[16], sz[16];
        if (!GetToken(params, 0, sx, sizeof sx) || !GetToken(params, 1, sy, sizeof sy))
            return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /gotopos [x] [y] [z]"), 1;
        GetToken(params, 2, sz, sizeof sz);
        if (IsPlayerInAnyVehicle(playerid)) RemovePlayerFromVehicle(playerid);
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        if (sz[0] == '\0') SetPlayerPosFindZ(playerid, floatstr(sx), floatstr(sy), 100.0);
        else SetPlayerPos(playerid, floatstr(sx), floatstr(sy), floatstr(sz));
        return 1;
    }
    if (!strcmp(cmd, "/mypos", true))
    {
        if (!IsAdminLevel(playerid, 1)) return 0;
        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        format(msg, sizeof msg, "موقعك: %.2f, %.2f, %.2f  الاتجاه %.1f", x, y, z, a);
        SendClientMessage(playerid, COLOR_YELLOW, msg);
        printf("[mypos] %.2f, %.2f, %.2f, %.1f", x, y, z, a);
        return 1;
    }
    if (!strcmp(cmd, "/ban", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        if (Player[target][pAdmin] >= Player[playerid][pAdmin] && target != playerid)
            return SendClientMessage(playerid, COLOR_GREY, "لا يمكنك حظر مشرف بمستواك أو أعلى."), 1;
        GetToken(params, 1, tok, sizeof tok);
        new days = strval(tok);
        if (days < 0 || days > 3650) days = 0;
        GetRest(params, 2, rest, sizeof rest);
        if (rest[0] == '\0') rest = "مخالفة القوانين";
        Admin_Ban(playerid, target, days, rest);
        return 1;
    }
    if (!strcmp(cmd, "/unban", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        GetToken(params, 0, tok, sizeof tok);
        if (!IsValidRPName(tok)) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /unban [Firstname_Lastname]"), 1;
        new query[128];
        format(query, sizeof query, "DELETE FROM bans WHERE name='%s'", tok);
        DBExec(query);
        format(msg, sizeof msg, "فك الحظر عن %s.", tok);
        Admin_Log(playerid, msg);
        return 1;
    }

    if (!strcmp(cmd, "/veh", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new model = strval(params);
        if (model < 400 || model > 611) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /veh [موديل 400-611]"), 1;
        if (gAdminVeh[playerid] != INVALID_VEHICLE_ID) DestroyVehicle(gAdminVeh[playerid]);
        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        new vid = CreateVehicle(model, x + 3.0, y, z + 0.5, a, -1, -1, -1);
        gAdminVeh[playerid] = vid;
        if (vid != INVALID_VEHICLE_ID)
        {
            Mods_FixColors(vid);
            Keys_SetOwner(vid, INVALID_PLAYER_ID);  // public: whoever drives it holds the key
            LinkVehicleToInterior(vid, GetPlayerInterior(playerid));
            SetVehicleVirtualWorld(vid, GetPlayerVirtualWorld(playerid));
        }
        return 1;
    }
    if (!strcmp(cmd, "/dveh", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new vid = GetPlayerVehicleID(playerid);
        if (!vid && gAdminVeh[playerid] != INVALID_VEHICLE_ID) vid = gAdminVeh[playerid];
        if (!vid) return SendClientMessage(playerid, COLOR_GREY, "اركب السيارة التي تريد حذفها."), 1;
        if (vid == gAdminVeh[playerid]) gAdminVeh[playerid] = INVALID_VEHICLE_ID;
        DestroyVehicle(vid);
        return 1;
    }
    if (!strcmp(cmd, "/fix", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new vid = GetPlayerVehicleID(playerid);
        if (!vid) return SendClientMessage(playerid, COLOR_GREY, "اركب السيارة أولًا."), 1;
        RepairVehicle(vid);
        SetVehicleHealth(vid, 1000.0);
        return 1;
    }
    if (!strcmp(cmd, "/ann", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /ann [الإعلان]"), 1;
        format(msg, sizeof msg, "[إعلان الإدارة] %s", params);
        SendClientMessageToAll(COLOR_YELLOW, msg);
        return 1;
    }
    if (!strcmp(cmd, "/settime", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new h = strval(params);
        if (h < 0 || h > 23) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /settime [0-23]"), 1;
        SetWorldTime(h);
        return 1;
    }
    if (!strcmp(cmd, "/setweather", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        new w = strval(params);
        if (w < 0 || w > 45) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /setweather [0-45]"), 1;
        SetWeather(w);
        return 1;
    }
    if (!strcmp(cmd, "/setskin", true))
    {
        if (!IsAdminLevel(playerid, 2)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new skin = strval(tok);
        if (skin != 56 && skin != 60) return SendClientMessage(playerid, COLOR_GREY, "السكنات المتاحة: 60 (رجل) أو 56 (امرأة)."), 1;
        Player[target][pSkin] = skin;
        if (!Player[target][pAduty]) SetPlayerSkin(target, skin);
        SavePlayer(target);
        return 1;
    }

    // ---------- level 3 ----------
    if (!strcmp(cmd, "/setadmin", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new level = strval(tok);
        if (level < 0 || level > 3) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /setadmin [لاعب] [0-3]"), 1;
        if (level == 0 && Player[target][pAduty]) Admin_SetDuty(target, false);
        SetAdminLevel(target, level);
        Admin_SendTools(target);
        format(msg, sizeof msg, "جعل %s مشرفًا من المستوى %d.", GetRPName(target), level);
        Admin_Log(playerid, msg);
        return 1;
    }
    if (!strcmp(cmd, "/givemoney", true) || !strcmp(cmd, "/setmoney", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new amount = strval(tok);
        if (!strcmp(cmd, "/setmoney", true)) GiveMoney(target, amount - Player[target][pMoney]);
        else GiveMoney(target, amount);
        SavePlayer(target);
        format(msg, sizeof msg, "%s مال %s (%d$). الرصيد الآن $%d.", !strcmp(cmd, "/setmoney", true) ? "ضبط" : "زاد", GetRPName(target), amount, Player[target][pMoney]);
        Admin_Log(playerid, msg);
        return 1;
    }
    if (!strcmp(cmd, "/setlevel", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        if (!Admin_Target(playerid, params, target)) return 1;
        GetToken(params, 1, tok, sizeof tok);
        new level = strval(tok);
        if (level < 1 || level > 500) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /setlevel [لاعب] [1-500]"), 1;
        Player[target][pLevel] = level;
        Player[target][pPlayMinutes] = Level_Need(level - 1);
        Level_Apply(target);
        SavePlayer(target);
        format(msg, sizeof msg, "ضبط مستوى %s على %d.", GetRPName(target), level);
        Admin_Log(playerid, msg);
        return 1;
    }
    // crash test: many different mod cars at the same time around you (/cleancars removes them)
    if (!strcmp(cmd, "/stresscars", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        new n = strval(params);
        if (n <= 0 || n > sizeof gStressCars) n = 30;
        new Float:x, Float:y, Float:z, made = 0;
        GetPlayerPos(playerid, x, y, z);
        for (new i = 0; i < n; i++)
        {
            if (gStressCars[i] != INVALID_VEHICLE_ID) continue;
            new ring = i / 10, slot = i % 10;
            new Float:ang = slot * 36.0, Float:r = 7.0 + ring * 6.0;
            new vid = CreateVehicle(gCatalog[i % CATALOG_SIZE][ctModel], x + r * floatcos(ang, degrees), y + r * floatsin(ang, degrees), z + 1.0, ang + 90.0, -1, -1, -1);
            if (vid == INVALID_VEHICLE_ID) break;
            Mods_FixColors(vid);
            Keys_SetOwner(vid, INVALID_PLAYER_ID);
            gStressCars[i] = vid;
            made++;
        }
        format(msg, sizeof msg, "أنزلت %d سيارة مختلفة حولك لاختبار الأداء. /cleancars لإزالتها.", made);
        SendClientMessage(playerid, COLOR_YELLOW, msg);
        return 1;
    }
    if (!strcmp(cmd, "/cleancars", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        for (new i = 0; i < sizeof gStressCars; i++)
        {
            if (gStressCars[i] != INVALID_VEHICLE_ID) { DestroyVehicle(gStressCars[i]); gStressCars[i] = INVALID_VEHICLE_ID; }
        }
        SendClientMessage(playerid, COLOR_YELLOW, "أُزيلت سيارات الاختبار.");
        return 1;
    }
    if (!strcmp(cmd, "/betakeys", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        new used, total;
        Beta_Stats(used, total);
        format(msg, sizeof msg, "أكواد المختبرين: %d مستخدم من %d. القائمة في scriptfiles/beta_keys.txt", used, total);
        SendClientMessage(playerid, COLOR_YELLOW, msg);
        return 1;
    }
    if (!strcmp(cmd, "/resetkey", true))
    {
        if (!IsAdminLevel(playerid, 3)) return 0;
        GetToken(params, 0, tok, sizeof tok);
        for (new i = 0; tok[i] != '\0'; i++) if (tok[i] >= 'a' && tok[i] <= 'z') tok[i] -= 32;
        if (!Beta_ResetCode(tok)) return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /resetkey AIRP-XXXX-XXXX"), 1;
        format(msg, sizeof msg, "حرّر الكود %s ليُستخدم على جهاز آخر.", tok);
        Admin_Log(playerid, msg);
        return 1;
    }
    return 0;
}

stock Admin_OnDisconnect(playerid)
{
    if (gDutyLabel[playerid] != INVALID_3DTEXT_ID)
    {
        Delete3DTextLabel(gDutyLabel[playerid]);
        gDutyLabel[playerid] = INVALID_3DTEXT_ID;
    }
    if (gAdminVeh[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(gAdminVeh[playerid]);
        gAdminVeh[playerid] = INVALID_VEHICLE_ID;
    }
    gSpecTarget[playerid] = INVALID_PLAYER_ID;
    // stop everyone watching this player
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gSpecTarget[i] == playerid && IsPlayerConnected(i))
        {
            Admin_SpecOff(i);
            SendClientMessage(i, COLOR_GREY, "خرج اللاعب الذي كنت تراقبه.");
        }
    }
}

// mute check for chat.inc
stock bool:Admin_IsMuted(playerid)
{
    if (Player[playerid][pMutedUntil] <= gettime()) return false;
    new msg[96];
    format(msg, sizeof msg, "أنت مكتوم. المتبقي: %d دقيقة.", (Player[playerid][pMutedUntil] - gettime()) / 60 + 1);
    SendClientMessage(playerid, COLOR_RED, msg);
    return true;
}
