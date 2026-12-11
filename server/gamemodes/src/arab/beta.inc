/*
    Arab Island RP - closed beta: tester codes + app version check.

    The 200 tester codes live in scriptfiles/beta_keys.txt (one per line, made
    by tools/make-beta-keys.py). They are copied into the beta_keys table at
    start (existing codes are kept), so the list never changes on the host.

    After the login the server asks the app:      #ARBETA:req
    and the app answers (hidden from chat):       /beta <versionCode> <deviceId> <code or ->
      - versionCode lower than MIN_APP_VERSION  -> "update the app" and kick
      - a device that already used a code        -> in
      - a free code                              -> bound to this device, in
      - otherwise a dialog asks for the code; the app saves it after "#ARBETA:ok:<code>"
    One code works on one device only. Admins skip the code (not the version).
    An app too old to answer is kicked after BETA_TIMEOUT_S with an update message.
*/

#if defined _arab_beta_included
    #endinput
#endif
#define _arab_beta_included

#define BETA_ENABLED        false   // open test: no tester codes
#define MIN_APP_VERSION     6           // app versionCode; raise it with every required update
#define BETA_TIMEOUT_S      10
#define DIALOG_BETA         130

forward bool:Beta_ValidCode(const code[]);

static gBetaDevice[MAX_PLAYERS][65];
static gBetaTimer[MAX_PLAYERS];
static bool:gBetaWaiting[MAX_PLAYERS];

stock Beta_Init()
{
    DBExec("CREATE TABLE IF NOT EXISTS beta_keys (code TEXT PRIMARY KEY, device TEXT DEFAULT '', used_by TEXT DEFAULT '', used_at INTEGER DEFAULT 0)");
    new File:f = fopen("beta_keys.txt", io_read);
    if (!f)
    {
        print("[beta] scriptfiles/beta_keys.txt not found (no new codes added)");
        return;
    }
    new line[40], code[20], query[128], added = 0;
    while (fread(f, line))
    {
        code[0] = '\0';
        for (new i = 0, j = 0; line[i] != '\0' && j < sizeof code - 1; i++)
        {
            if ((line[i] >= 'A' && line[i] <= 'Z') || (line[i] >= '0' && line[i] <= '9') || line[i] == '-')
            {
                code[j++] = line[i];
                code[j] = '\0';
            }
        }
        if (!Beta_ValidCode(code)) continue;
        format(query, sizeof query, "INSERT OR IGNORE INTO beta_keys (code) VALUES ('%s')", code);
        DBExec(query);
        added++;
    }
    fclose(f);
    printf("[beta] %d tester codes checked", added);
}

// AIRP-XXXX-XXXX with A-Z / 2-9 only (safe to put in SQL)
stock bool:Beta_ValidCode(const code[])
{
    if (strlen(code) != 14) return false;
    for (new i = 0; i < 14; i++)
    {
        new c = code[i];
        if (i == 4 || i == 9) { if (c != '-') return false; continue; }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
    }
    return code[0] == 'A' && code[1] == 'I' && code[2] == 'R' && code[3] == 'P';
}

static bool:Beta_ValidDevice(const dev[])
{
    new len = strlen(dev);
    if (len < 16 || len > 64) return false;
    for (new i = 0; i < len; i++)
    {
        new c = dev[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

static Beta_Pass(playerid, const code[])
{
    gBetaWaiting[playerid] = false;
    if (gBetaTimer[playerid]) { KillTimer(gBetaTimer[playerid]); gBetaTimer[playerid] = 0; }
    Player[playerid][pBetaOk] = true;
    if (code[0] != '\0')
    {
        new msg[40];
        format(msg, sizeof msg, "#ARBETA:ok:%s", code);
        SendClientMessage(playerid, -1, msg);
    }
    Spawn_AfterLogin(playerid);
}

static Beta_AskCode(playerid, const why[])
{
    new body[256];
    format(body, sizeof body,
        "%s\n\nهذه نسخة تجريبية مخصّصة للمختبرين.\nأدخل كود المختبرين (مثل AIRP-ABCD-1234).\nيعمل كل كود على جهاز واحد فقط.", why);
    ShowPlayerDialog(playerid, DIALOG_BETA, DIALOG_STYLE_INPUT, "كود المختبرين", body, "دخول", "خروج");
}

// called by accounts.inc right after a successful login / register
stock Beta_AfterLogin(playerid)
{
    Admin_CheckOwner(playerid);   // owners skip the tester code
    if (!BETA_ENABLED) { Beta_Pass(playerid, ""); return; }   // open test: straight in
    gBetaDevice[playerid][0] = '\0';
    gBetaWaiting[playerid] = true;
    SendClientMessage(playerid, -1, "#ARBETA:req");
    if (gBetaTimer[playerid]) KillTimer(gBetaTimer[playerid]);
    gBetaTimer[playerid] = SetTimerEx("Beta_Timeout", BETA_TIMEOUT_S * 1000, false, "i", playerid);
}

forward Beta_Timeout(playerid);
public Beta_Timeout(playerid)
{
    gBetaTimer[playerid] = 0;
    if (!IsPlayerConnected(playerid) || !gBetaWaiting[playerid]) return 0;
    SendClientMessage(playerid, COLOR_RED, "يوجد تحديث جديد للعبة. افتح التطبيق وحدّثه، ثم ادخل مرة أخرى.");
    KickEx(playerid);
    return 1;
}

// tries the device first, then the given code; returns true when the player may play
static bool:Beta_TryCode(playerid, const code[], why[], whysize)
{
    new query[160], DBResult:r;
    format(query, sizeof query, "SELECT code FROM beta_keys WHERE device='%s' LIMIT 1", gBetaDevice[playerid]);
    r = DB_ExecuteQuery(gDB, query);
    if (r != DBResult:0)
    {
        new found[20];
        if (DB_GetRowCount(r) > 0) DB_GetFieldString(r, 0, found, sizeof found);
        DB_FreeResultSet(r);
        if (found[0] != '\0') { Beta_Pass(playerid, found); return true; }
    }
    if (!Beta_ValidCode(code))
    {
        format(why, whysize, "%s", code[0] == '\0' ? "مرحبًا بك في النسخة التجريبية." : "صيغة الكود غير صحيحة.");
        return false;
    }
    format(query, sizeof query, "SELECT device FROM beta_keys WHERE code='%s' LIMIT 1", code);
    r = DB_ExecuteQuery(gDB, query);
    if (r == DBResult:0) { format(why, whysize, "تعذّر التحقق من الكود، حاول مرة أخرى."); return false; }
    new rows = DB_GetRowCount(r), dev[65];
    if (rows > 0) DB_GetFieldString(r, 0, dev, sizeof dev);
    DB_FreeResultSet(r);
    if (rows == 0) { format(why, whysize, "هذا الكود غير موجود."); return false; }
    if (dev[0] != '\0') { format(why, whysize, "هذا الكود مستخدم على جهاز آخر."); return false; }

    format(query, sizeof query, "UPDATE beta_keys SET device='%s', used_by='%s', used_at=%d WHERE code='%s' AND device=''",
        gBetaDevice[playerid], GetName(playerid), gettime(), code);
    DBExec(query);
    Beta_Pass(playerid, code);
    return true;
}

// "/beta <versionCode> <deviceId> <code or ->" (sent by the app, hidden)
stock Beta_OnCommand(playerid, const cmd[], const params[])
{
    if (strcmp(cmd, "/beta", true)) return 0;
    if (!gBetaWaiting[playerid] || gBetaDevice[playerid][0] != '\0') return 1;

    new ver[12], dev[65], code[20];
    GetToken(params, 0, ver, sizeof ver);
    GetToken(params, 1, dev, sizeof dev);
    GetToken(params, 2, code, sizeof code);

    if (strval(ver) < MIN_APP_VERSION)
    {
        gBetaWaiting[playerid] = false;
        SendClientMessage(playerid, COLOR_RED, "يوجد تحديث جديد للعبة. افتح التطبيق وحدّثه، ثم ادخل مرة أخرى.");
        KickEx(playerid);
        return 1;
    }
    if (!Beta_ValidDevice(dev))
    {
        gBetaWaiting[playerid] = false;
        SendClientMessage(playerid, COLOR_RED, "تعذّر التعرف على جهازك. أعد تثبيت التطبيق من المصدر الرسمي.");
        KickEx(playerid);
        return 1;
    }
    format(gBetaDevice[playerid], sizeof gBetaDevice[], "%s", dev);
    if (gBetaTimer[playerid]) { KillTimer(gBetaTimer[playerid]); gBetaTimer[playerid] = 0; }

    if (!BETA_ENABLED || Player[playerid][pAdmin] > 0) { Beta_Pass(playerid, ""); return 1; }

    new why[96];
    if (!Beta_TryCode(playerid, code, why, sizeof why))
    {
        // The code is typed in the app (launcher) before "Play", not in a dialog here:
        // tell the app to forget the bad code so it asks again next time, and leave.
        gBetaWaiting[playerid] = false;
        // reason for the app: none (no code), used (another device), wrong, error
        new tag[8] = "wrong";
        if (code[0] == '-' || code[0] == '\0') tag = "none";
        else if (strfind(why, "جهاز آخر") != -1) tag = "used";
        else if (strfind(why, "تعذّر") != -1) tag = "error";
        new bad[24];
        format(bad, sizeof bad, "#ARBETA:bad:%s", tag);
        SendClientMessage(playerid, -1, bad);
        new msg[160];
        if (code[0] == '-' || code[0] == '\0')
            format(msg, sizeof msg, "هذه نسخة تجريبية للمختبرين. أدخل كود المختبرين في التطبيق عند الضغط على «العب».");
        else
            format(msg, sizeof msg, "كود المختبرين غير صالح: %s أدخل كوداً صحيحاً في التطبيق.", why);
        SendClientMessage(playerid, COLOR_RED, msg);
        KickEx(playerid);
    }
    return 1;
}

stock Beta_OnDialog(playerid, dialogid, response, const inputtext[])
{
    if (dialogid != DIALOG_BETA) return 0;
    if (!response || !gBetaWaiting[playerid]) { KickEx(playerid); return 1; }
    new code[20];
    for (new i = 0, j = 0; inputtext[i] != '\0' && j < sizeof code - 1; i++)
    {
        new c = inputtext[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-') { code[j++] = c; code[j] = '\0'; }
    }
    new why[96];
    if (!Beta_TryCode(playerid, code, why, sizeof why)) Beta_AskCode(playerid, why);
    return 1;
}

stock Beta_OnDisconnect(playerid)
{
    if (gBetaTimer[playerid]) { KillTimer(gBetaTimer[playerid]); gBetaTimer[playerid] = 0; }
    gBetaWaiting[playerid] = false;
    gBetaDevice[playerid][0] = '\0';
}

// admin: how many codes are used
stock Beta_Stats(&used, &total)
{
    used = 0; total = 0;
    new DBResult:r = DB_ExecuteQuery(gDB, "SELECT COUNT(*), SUM(device<>'') FROM beta_keys");
    if (r != DBResult:0)
    {
        if (DB_GetRowCount(r) > 0) { total = DB_GetFieldInt(r, 0); used = DB_GetFieldInt(r, 1); }
        DB_FreeResultSet(r);
    }
}

// admin: free a code so it can be used on another device
stock bool:Beta_ResetCode(const code[])
{
    if (!Beta_ValidCode(code)) return false;
    new query[128];
    format(query, sizeof query, "UPDATE beta_keys SET device='', used_by='', used_at=0 WHERE code='%s'", code);
    DBExec(query);
    return true;
}
