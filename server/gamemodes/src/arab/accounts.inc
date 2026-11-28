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
        "أهلاً فيك في " SERVER_NAME " يا %s\n\nهذا الاسم مو مسجل.\nاختار كلمة سر (من 6 إلى 32 حرف):",
        GetRPName(playerid));
    ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD, "تسجيل حساب جديد", text, "تسجيل", "خروج");
}

stock ShowLoginDialog(playerid)
{
    new text[256];
    format(text, sizeof text,
        "أهلاً بعودتك يا %s\n\nاكتب كلمة السر عشان تدخل.\nالمحاولات الباقية: %d",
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

    if (!IsValidRPName(GetName(playerid)))
    {
        SendClientMessage(playerid, COLOR_RED, "اسمك لازم يكون بالشكل Ahmed_Ali (اسم_عائلة بالإنجليزي).");
        SendClientMessage(playerid, COLOR_RED, "غيّر اسمك من اللانشر وادخل مرة ثانية.");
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

// returns 1 if the dialog belonged to this module
stock Accounts_OnDialog(playerid, dialogid, response, const inputtext[])
{
    if (dialogid == DIALOG_REGISTER)
    {
        if (!response) { KickEx(playerid); return 1; }

        new len = strlen(inputtext);
        if (len < 6 || len > 32)
        {
            SendClientMessage(playerid, COLOR_RED, "كلمة السر لازم تكون من 6 إلى 32 حرف.");
            ShowRegisterDialog(playerid);
            return 1;
        }

        new salt[17], hash[65];
        GenerateSalt(salt, sizeof salt);
        SHA256_PassHash(inputtext, salt, hash, sizeof hash);
        CreateAccount(playerid, hash, salt);

        if (!LoadAccount(playerid))
        {
            SendClientMessage(playerid, COLOR_RED, "صار خطأ في التسجيل، ادخل مرة ثانية.");
            KickEx(playerid);
            return 1;
        }

        Player[playerid][pLogged] = true;
        SendClientMessage(playerid, COLOR_GREEN, "تم إنشاء حسابك! أخذت 5000$ تبدأ فيها حياتك الجديدة.");
        SendClientMessage(playerid, COLOR_BLUE, "اكتب /help عشان تشوف الأوامر.");
        SpawnLoggedPlayer(playerid);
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
                SendClientMessage(playerid, COLOR_RED, "كلمة السر غلط أكثر من مرة.");
                KickEx(playerid);
                return 1;
            }
            SendClientMessage(playerid, COLOR_RED, "كلمة السر غلط.");
            ShowLoginDialog(playerid);
            return 1;
        }

        Player[playerid][pLogged] = true;
        new msg[128];
        format(msg, sizeof msg, "أهلاً بعودتك يا %s، فلوسك: $%d", GetRPName(playerid), Player[playerid][pMoney]);
        SendClientMessage(playerid, COLOR_GREEN, msg);
        SpawnLoggedPlayer(playerid);
        return 1;
    }
    return 0;
}
