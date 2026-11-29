/*
    Arab Island RP - accounts: register / login dialogs, spawn.
*/

#if defined _arab_accounts_included
    #endinput
#endif
#define _arab_accounts_included

stock ShowRegisterDialog(playerid)
{
    new text[256];
    format(text, sizeof text,
        "أهلًا بك في " SERVER_NAME " يا %s\n\nهذا الاسم غير مسجّل.\nاختر كلمة مرور (من 6 إلى 32 حرفًا):",
        GetRPName(playerid));
    ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD, "تسجيل حساب جديد", text, "تسجيل", "خروج");
}

stock ShowLoginDialog(playerid)
{
    new text[256];
    format(text, sizeof text,
        "أهلًا بعودتك يا %s\n\nأدخل كلمة المرور للدخول.\nالمحاولات المتبقية: %d",
        GetRPName(playerid), MAX_LOGIN_TRIES - Player[playerid][pLoginTries]);
    ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD, "تسجيل الدخول", text, "دخول", "خروج");
}

stock SpawnLoggedPlayer(playerid)
{
    new Float:x = Player[playerid][pX], Float:y = Player[playerid][pY],
        Float:z = Player[playerid][pZ], Float:a = Player[playerid][pA];

    if (x == 0.0 && y == 0.0 && z == 0.0)
    {
        x = SPAWN_X; y = SPAWN_Y; z = SPAWN_Z; a = SPAWN_A;
        Player[playerid][pInterior] = 0;
    }

    SetSpawnInfo(playerid, NO_TEAM, Player[playerid][pSkin], x, y, z, a,
        WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);
    TogglePlayerSpectating(playerid, false);
}

stock Accounts_OnConnect(playerid)
{
    static const empty[E_PLAYER];
    Player[playerid] = empty;

    if (IsReservedName(GetName(playerid)))
    {
        SendClientMessage(playerid, COLOR_RED, "هذا اسم للمثال فقط ولا يصلح. اختر اسمًا خاصًا لشخصيتك من التطبيق.");
        KickEx(playerid);
        return;
    }
    if (!IsValidRPName(GetName(playerid)))
    {
        SendClientMessage(playerid, COLOR_RED, "يجب أن يكون اسمك بالشكل Ahmed_Ali (الاسم_العائلة بالإنجليزية).");
        SendClientMessage(playerid, COLOR_RED, "غيّر اسمك من التطبيق ثم ادخل مرة أخرى.");
        KickEx(playerid);
        return;
    }
    SendClientMessage(playerid, COLOR_PURPLE, "أهلاً وسهلاً في " SERVER_NAME);
}

stock Accounts_OnRequestClass(playerid)
{
    if (Player[playerid][pLogged])
    {
        SpawnLoggedPlayer(playerid);
        return;
    }
    if (Player[playerid][pDialogShown]) return;

    Player[playerid][pDialogShown] = true;
    TogglePlayerSpectating(playerid, true);
    SetPlayerCameraPos(playerid, 1500.0, -1650.0, 90.0);
    SetPlayerCameraLookAt(playerid, 1480.0, -1760.0, 20.0);

    if (LoadAccount(playerid)) ShowLoginDialog(playerid);
    else ShowRegisterDialog(playerid);
}

stock Accounts_OnSpawn(playerid)
{
    if (!Player[playerid][pLogged])
    {
        KickEx(playerid);
        return;
    }
    SetPlayerSkin(playerid, Player[playerid][pSkin]);
    SetPlayerInterior(playerid, Player[playerid][pInterior]);
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, Player[playerid][pMoney]);
    SetCameraBehindPlayer(playerid);
}

// /linkkey <32 hex chars>: sent by the Arab Island app right after a login.
stock Accounts_OnCommand(playerid, const cmd[], const params[])
{
    if (strcmp(cmd, "/linkkey", true)) return 0;
    if (Player[playerid][pLinkUntil] == 0 || gettime() > Player[playerid][pLinkUntil]) return 1;
    Player[playerid][pLinkUntil] = 0;

    if (strlen(params) != 32) return 1;
    for (new i = 0; i < 32; i++)
    {
        new ch = params[i];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return 1;
    }

    new salt[17], hash[65];
    GenerateSalt(salt, sizeof salt);
    SHA256_PassHash(params, salt, hash, sizeof hash);
    UpdatePassword(playerid, hash, salt);
    SendClientMessage(playerid, COLOR_GREEN, "تم ربط حسابك بالتطبيق. ستدخل من الآن تلقائيًا دون كلمة مرور.");
    return 1;
}

// returns 1 if the dialog belonged to this module
stock Accounts_OnDialog(playerid, dialogid, response, const inputtext[])
{
    if (dialogid == DIALOG_REGISTER)
    {
        if (!response) { KickEx(playerid); return 1; }

        new len = strlen(inputtext);
        if (len < 6 || len > 32)
        {
            SendClientMessage(playerid, COLOR_RED, "يجب أن تتكون كلمة المرور من 6 إلى 32 حرفًا.");
            ShowRegisterDialog(playerid);
            return 1;
        }

        new salt[17], hash[65];
        GenerateSalt(salt, sizeof salt);
        SHA256_PassHash(inputtext, salt, hash, sizeof hash);
        CreateAccount(playerid, hash, salt);

        if (!LoadAccount(playerid))
        {
            SendClientMessage(playerid, COLOR_RED, "حدث خطأ في التسجيل، ادخل مرة أخرى.");
            KickEx(playerid);
            return 1;
        }

        Player[playerid][pLogged] = true;
        SendClientMessage(playerid, COLOR_GREEN, "تم إنشاء حسابك! حصلت على 5000$ لتبدأ بها حياتك الجديدة.");
        SendClientMessage(playerid, COLOR_BLUE, "اكتب /help لعرض الأوامر.");
        Beta_AfterLogin(playerid);
        return 1;
    }

    if (dialogid == DIALOG_LOGIN)
    {
        if (!response) { KickEx(playerid); return 1; }

        new hash[65];
        SHA256_PassHash(inputtext, Player[playerid][pSalt], hash, sizeof hash);

        if (hash[0] == '\0' || strcmp(hash, Player[playerid][pHash], false) != 0)
        {
            Player[playerid][pLoginTries]++;
            if (Player[playerid][pLoginTries] >= MAX_LOGIN_TRIES)
            {
                SendClientMessage(playerid, COLOR_RED, "أدخلت كلمة مرور خاطئة عدة مرات.");
                KickEx(playerid);
                return 1;
            }
            SendClientMessage(playerid, COLOR_RED, "كلمة المرور غير صحيحة.");
            ShowLoginDialog(playerid);
            return 1;
        }

        Player[playerid][pLogged] = true;
        new msg[128];
        format(msg, sizeof msg, "أهلًا بعودتك يا %s، رصيدك: $%d", GetRPName(playerid), Player[playerid][pMoney]);
        SendClientMessage(playerid, COLOR_GREEN, msg);

        // Accounts made with a typed password: let the Arab Island app replace it
        // with its sign-in key (the app answers with /linkkey, hidden from chat).
        Player[playerid][pLinkUntil] = gettime() + 60;
        SendClientMessage(playerid, -1, "#ARAUTH:link");
        Beta_AfterLogin(playerid);
        return 1;
    }
    return 0;
}
