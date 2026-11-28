/*
    Arab Island RP - roleplay chat and general commands.
*/

#if defined _arab_chat_included
    #endinput
#endif
#define _arab_chat_included

// local chat: only players around you hear you
stock Chat_OnText(playerid, const text[])
{
    if (!IsLogged(playerid)) return 0;
    new msg[144];
    format(msg, sizeof msg, "%s يقول: %s", GetRPName(playerid), text);
    ProxMessage(playerid, CHAT_RANGE, COLOR_WHITE, msg);
    return 0; // never send the default global chat
}

stock ShowHelp(playerid)
{
    ShowPlayerDialog(playerid, DIALOG_HELP, DIALOG_STYLE_MSGBOX, "الأوامر",
        "الشات:\n\
/me [فعل]  - تسوي حركة\n\
/do [وصف]  - تصف شي حولك\n\
/b [كلام]  - كلام خارج الرول (OOC)\n\
/s [كلام]  - تصارخ\n\n\
معلومات:\n\
/stats  - معلوماتك\n\n\
الوظائف:\n\
/job  - تتوظف (عند مقر التوصيل)\n\
/work  - تبدأ الشغل\n\
/stopwork  - توقف الشغل\n\
/quitjob  - تستقيل",
        "تمام", "");
}

// returns 1 if handled
stock Chat_OnCommand(playerid, const cmd[], const params[])
{
    new msg[144];

    if (!strcmp(cmd, "/help", true) || !strcmp(cmd, "/commands", true))
    {
        ShowHelp(playerid);
        return 1;
    }

    if (!strcmp(cmd, "/stats", true))
    {
        new jobname[24] = "عاطل";
        if (Player[playerid][pJob] == JOB_DELIVERY) jobname = "سائق توصيل";
        format(msg, sizeof msg, "الاسم: %s  |  الفلوس: $%d  |  الوظيفة: %s  |  التوصيلات: %d",
            GetRPName(playerid), Player[playerid][pMoney], jobname, Player[playerid][pDeliveries]);
        SendClientMessage(playerid, COLOR_BLUE, msg);
        return 1;
    }

    if (!strcmp(cmd, "/me", true))
    {
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /me [فعل]"), 1;
        format(msg, sizeof msg, "* %s %s", GetRPName(playerid), params);
        ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
        return 1;
    }

    if (!strcmp(cmd, "/do", true))
    {
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /do [وصف]"), 1;
        format(msg, sizeof msg, "* %s (( %s ))", params, GetRPName(playerid));
        ProxMessage(playerid, CHAT_RANGE, COLOR_ME, msg);
        return 1;
    }

    if (!strcmp(cmd, "/b", true))
    {
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /b [كلام]"), 1;
        format(msg, sizeof msg, "(( %s: %s ))", GetRPName(playerid), params);
        ProxMessage(playerid, CHAT_RANGE, COLOR_OOC, msg);
        return 1;
    }

    if (!strcmp(cmd, "/s", true))
    {
        if (params[0] == '\0') return SendClientMessage(playerid, COLOR_GREY, "الاستخدام: /s [كلام]"), 1;
        format(msg, sizeof msg, "%s يصارخ: %s!", GetRPName(playerid), params);
        ProxMessage(playerid, SHOUT_RANGE, COLOR_WHITE, msg);
        return 1;
    }
    return 0;
}
