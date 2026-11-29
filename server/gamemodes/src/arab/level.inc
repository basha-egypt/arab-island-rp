/*
    Arab Island RP - levels (time played) and the players list.

    Every minute in game counts. Level L -> L+1 needs 30*L*(L+1) minutes in
    total (1 h for level 2, 3 h for level 3, 6 h for level 4 ...). The level is
    the player's score, so the client colours the [ID] above the head by level
    (blue for new players ... red for the highest).

    /players opens the players tab (interfaces/players):
        #ARUI:players|reset=1,me=<id>,n=<online>
        #ARUI:players|add=<id>:<name>:<level>:<ping>:<flag>;...   (flag 1 = admin on duty)
*/

#if defined _arab_level_included
    #endinput
#endif
#define _arab_level_included

stock Level_Need(level)
{
    return 30 * level * (level + 1);
}

stock Level_Apply(playerid)
{
    if (Player[playerid][pLevel] < 1) Player[playerid][pLevel] = 1;
    SetPlayerScore(playerid, Player[playerid][pLevel]);
}

stock Level_Init()
{
    SetTimer("Level_Tick", 60000, true);
}

forward Level_Tick();
public Level_Tick()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i) || Spawn_IsChoosing(i)) continue;
        Player[i][pPlayMinutes]++;
        if (Player[i][pPlayMinutes] >= Level_Need(Player[i][pLevel]))
        {
            Player[i][pLevel]++;
            Level_Apply(i);
            new msg[96];
            format(msg, sizeof msg, "ارتفع مستواك إلى %d! استمر في اللعب لترتقي أكثر.", Player[i][pLevel]);
            SendClientMessage(i, COLOR_GREEN, msg);
            PlayerPlaySound(i, 1058, 0.0, 0.0, 0.0);
            SavePlayer(i);
        }
    }
    return 1;
}

stock Players_Send(playerid)
{
    new online = 0;
    for (new i = 0; i < MAX_PLAYERS; i++) if (IsLogged(i)) online++;
    new msg[144], part[48];
    format(msg, sizeof msg, "#ARUI:players|reset=1,me=%d,n=%d", playerid, online);
    SendClientMessage(playerid, -1, msg);

    msg = "#ARUI:players|add=";
    new count = 0;
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (!IsLogged(i)) continue;
        format(part, sizeof part, "%d:%s:%d:%d:%d;", i, GetName(i), Player[i][pLevel], GetPlayerPing(i), Player[i][pAduty] ? 1 : 0);
        if (strlen(msg) + strlen(part) >= 140)
        {
            SendClientMessage(playerid, -1, msg);
            msg = "#ARUI:players|add=";
        }
        strcat(msg, part);
        count++;
    }
    if (count) SendClientMessage(playerid, -1, msg);
}

stock Level_OnCommand(playerid, const cmd[])
{
    if (!strcmp(cmd, "/players", true) || !strcmp(cmd, "/tab", true))
    {
        Players_Send(playerid);
        return 1;
    }
    if (!strcmp(cmd, "/level", true))
    {
        new msg[128], need = Level_Need(Player[playerid][pLevel]);
        format(msg, sizeof msg, "مستواك %d. ساعات اللعب: %d. المستوى التالي بعد %d دقيقة.",
            Player[playerid][pLevel], Player[playerid][pPlayMinutes] / 60, need - Player[playerid][pPlayMinutes]);
        SendClientMessage(playerid, COLOR_BLUE, msg);
        return 1;
    }
    return 0;
}
