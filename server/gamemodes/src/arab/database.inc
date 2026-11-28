/*
    Arab Island RP - database (SQLite, scriptfiles/arab_rp.db).
    Names are validated (letters + one underscore) before they ever reach SQL,
    and every other value is a number or a hex hash, so queries stay safe.
*/

#if defined _arab_database_included
    #endinput
#endif
#define _arab_database_included

new DB:gDB;

stock DBExec(const query[])
{
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r != DBResult:0) DB_FreeResultSet(r);
}

stock Database_Init()
{
    gDB = DB_Open(DB_FILE);
    if (gDB == DB:0)
    {
        print("[ERROR] Could not open database " DB_FILE);
        return;
    }
    DBExec("CREATE TABLE IF NOT EXISTS accounts (\
        id INTEGER PRIMARY KEY AUTOINCREMENT,\
        name TEXT UNIQUE NOT NULL COLLATE NOCASE,\
        hash TEXT NOT NULL,\
        salt TEXT NOT NULL,\
        money INTEGER DEFAULT 0,\
        skin INTEGER DEFAULT 60,\
        job INTEGER DEFAULT 0,\
        deliveries INTEGER DEFAULT 0,\
        admin INTEGER DEFAULT 0,\
        x REAL DEFAULT 0, y REAL DEFAULT 0, z REAL DEFAULT 0, a REAL DEFAULT 0,\
        interior INTEGER DEFAULT 0)");
    // upgrade older databases created before the admin column existed
    DBExec("ALTER TABLE accounts ADD COLUMN admin INTEGER DEFAULT 0");
}

stock Database_Close()
{
    if (gDB != DB:0) DB_Close(gDB);
}

// true if the account exists; fills Player[playerid]
stock bool:LoadAccount(playerid)
{
    new query[128];
    format(query, sizeof query, "SELECT * FROM accounts WHERE name = '%s' LIMIT 1", GetName(playerid));
    new DBResult:r = DB_ExecuteQuery(gDB, query);
    if (r == DBResult:0) return false;

    new bool:found = false;
    if (DB_GetRowCount(r) > 0)
    {
        found = true;
        Player[playerid][pID] = DB_GetFieldIntByName(r, "id");
        DB_GetFieldStringByName(r, "hash", Player[playerid][pHash], 65);
        DB_GetFieldStringByName(r, "salt", Player[playerid][pSalt], 17);
        Player[playerid][pMoney] = DB_GetFieldIntByName(r, "money");
        Player[playerid][pSkin] = DB_GetFieldIntByName(r, "skin");
        Player[playerid][pJob] = DB_GetFieldIntByName(r, "job");
        Player[playerid][pDeliveries] = DB_GetFieldIntByName(r, "deliveries");
        Player[playerid][pAdmin] = DB_GetFieldIntByName(r, "admin");
        Player[playerid][pX] = DB_GetFieldFloatByName(r, "x");
        Player[playerid][pY] = DB_GetFieldFloatByName(r, "y");
        Player[playerid][pZ] = DB_GetFieldFloatByName(r, "z");
        Player[playerid][pA] = DB_GetFieldFloatByName(r, "a");
        Player[playerid][pInterior] = DB_GetFieldIntByName(r, "interior");
    }
    DB_FreeResultSet(r);
    return found;
}

stock CreateAccount(playerid, const hash[], const salt[])
{
    new query[256];
    format(query, sizeof query,
        "INSERT INTO accounts (name, hash, salt, money, skin) VALUES ('%s', '%s', '%s', %d, %d)",
        GetName(playerid), hash, salt, START_MONEY, DEFAULT_SKIN);
    DBExec(query);
}

stock SavePlayer(playerid)
{
    if (!IsLogged(playerid)) return;

    new PLAYER_STATE:pstate = GetPlayerState(playerid);
    if (pstate != PLAYER_STATE_NONE && pstate != PLAYER_STATE_SPECTATING && pstate != PLAYER_STATE_WASTED)
    {
        GetPlayerPos(playerid, Player[playerid][pX], Player[playerid][pY], Player[playerid][pZ]);
        GetPlayerFacingAngle(playerid, Player[playerid][pA]);
        Player[playerid][pInterior] = GetPlayerInterior(playerid);
    }

    new query[320];
    format(query, sizeof query,
        "UPDATE accounts SET money=%d, skin=%d, job=%d, deliveries=%d, x=%f, y=%f, z=%f, a=%f, interior=%d WHERE id=%d",
        Player[playerid][pMoney], Player[playerid][pSkin], Player[playerid][pJob], Player[playerid][pDeliveries],
        Player[playerid][pX], Player[playerid][pY], Player[playerid][pZ], Player[playerid][pA],
        Player[playerid][pInterior], Player[playerid][pID]);
    DBExec(query);
}

stock SetAdminLevel(playerid, level)
{
    if (!IsLogged(playerid)) return;
    Player[playerid][pAdmin] = level;
    new query[96];
    format(query, sizeof query, "UPDATE accounts SET admin=%d WHERE id=%d", level, Player[playerid][pID]);
    DBExec(query);
}

forward SaveAllPlayers();
public SaveAllPlayers()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsLogged(i)) SavePlayer(i);
    }
    return 1;
}
