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
    // upgrade older databases (each ALTER fails harmlessly once the column exists)
    DBExec("ALTER TABLE accounts ADD COLUMN admin INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN skin_chosen INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN house INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN org INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN level INTEGER DEFAULT 1");
    DBExec("ALTER TABLE accounts ADD COLUMN playtime INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN jail INTEGER DEFAULT 0");
    DBExec("ALTER TABLE accounts ADD COLUMN muted INTEGER DEFAULT 0");
    // the world moved from Los Santos to Arab Island: positions saved on the old map
    // are in the sea now, so forget them once (players start at the capital spawn)
    DBExec("CREATE TABLE IF NOT EXISTS meta (k TEXT PRIMARY KEY, v INTEGER DEFAULT 0)");
    DBExec("UPDATE accounts SET x=0, y=0, z=0, a=0, interior=0 WHERE NOT EXISTS (SELECT 1 FROM meta WHERE k='island_map')");
    DBExec("INSERT OR IGNORE INTO meta (k, v) VALUES ('island_map', 1)");
    DBExec("CREATE TABLE IF NOT EXISTS bans (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT COLLATE NOCASE, serial TEXT DEFAULT '', reason TEXT DEFAULT '', admin TEXT DEFAULT '', until INTEGER DEFAULT 0, made INTEGER DEFAULT 0)");
    // players from before the character screen already have their own skin
    DBExec("UPDATE accounts SET skin_chosen=1 WHERE skin<>60 AND skin_chosen=0");
    // only the two mod skins are allowed now: everyone else picks again
    DBExec("UPDATE accounts SET skin=60, skin_chosen=0 WHERE skin NOT IN (56,60)");
    DBExec("CREATE TABLE IF NOT EXISTS owned_vehicles (\
        id INTEGER PRIMARY KEY AUTOINCREMENT,\
        owner INTEGER NOT NULL,\
        model INTEGER NOT NULL,\
        c1 INTEGER DEFAULT 1,\
        c2 INTEGER DEFAULT 1)");
    // cars from the old mod list are gone from the game: remove them from garages
    DBExec("DELETE FROM owned_vehicles WHERE model NOT IN (438,554,422,482,566,421,529,458,559,561,415,480,451,541)");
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
        Player[playerid][pSkinChosen] = DB_GetFieldIntByName(r, "skin_chosen") != 0;
        Player[playerid][pHouse] = DB_GetFieldIntByName(r, "house");
        Player[playerid][pOrg] = DB_GetFieldIntByName(r, "org");
        Player[playerid][pLevel] = DB_GetFieldIntByName(r, "level");
        if (Player[playerid][pLevel] < 1) Player[playerid][pLevel] = 1;
        Player[playerid][pPlayMinutes] = DB_GetFieldIntByName(r, "playtime");
        Player[playerid][pJailMinutes] = DB_GetFieldIntByName(r, "jail");
        Player[playerid][pMutedUntil] = DB_GetFieldIntByName(r, "muted");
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
        Interiors_SavePos(playerid);   // inside a shop: come back at its door
    }

    new query[400];
    format(query, sizeof query,
        "UPDATE accounts SET money=%d, skin=%d, job=%d, deliveries=%d, x=%f, y=%f, z=%f, a=%f, interior=%d, level=%d, playtime=%d, jail=%d, muted=%d WHERE id=%d",
        Player[playerid][pMoney], Player[playerid][pSkin], Player[playerid][pJob], Player[playerid][pDeliveries],
        Player[playerid][pX], Player[playerid][pY], Player[playerid][pZ], Player[playerid][pA],
        Player[playerid][pInterior], Player[playerid][pLevel], Player[playerid][pPlayMinutes],
        Player[playerid][pJailMinutes], Player[playerid][pMutedUntil], Player[playerid][pID]);
    DBExec(query);
}

stock UpdatePassword(playerid, const hash[], const salt[])
{
    new query[200];
    format(query, sizeof query, "UPDATE accounts SET hash='%s', salt='%s' WHERE id=%d", hash, salt, Player[playerid][pID]);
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
