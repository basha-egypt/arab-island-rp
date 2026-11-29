/*
    Arab Island RP - voice chat (SampVoice 3.1 plugin, protocol 11 = the client's).

    Each player gets a local stream that follows them: players within
    VOICE_RANGE metres hear them while they hold the mic button (key 0x42).
    Admin-muted players cannot speak. Needs plugins/sampvoice (.dll on Windows,
    .so on Linux) listed in config.json "legacy_plugins".
*/

#if defined _arab_voice_included
    #endinput
#endif
#define _arab_voice_included

#include "sampvoice.inc"

#define VOICE_RANGE         35.0
#define VOICE_KEY           0x42

static SV_DLSTREAM:gVoiceStream[MAX_PLAYERS] = { SV_NULL, ... };

stock Voice_OnConnect(playerid)
{
    gVoiceStream[playerid] = SV_NULL;
    if (SvGetVersion(playerid) == SV_NULL) return;          // client without voice
    if (SvHasMicro(playerid) == SV_FALSE) return;           // no microphone permission
    gVoiceStream[playerid] = SvCreateDLStreamAtPlayer(VOICE_RANGE, SV_INFINITY, playerid, 0xFFFFFFFF, "");
    if (gVoiceStream[playerid] != SV_NULL) SvAddKey(playerid, VOICE_KEY);
}

stock Voice_OnDisconnect(playerid)
{
    if (gVoiceStream[playerid] != SV_NULL)
    {
        SvDeleteStream(gVoiceStream[playerid]);
        gVoiceStream[playerid] = SV_NULL;
    }
}

public SV_VOID:OnPlayerActivationKeyPress(SV_UINT:playerid, SV_UINT:keyid)
{
    if (keyid != VOICE_KEY || playerid >= MAX_PLAYERS || gVoiceStream[playerid] == SV_NULL) return;
    if (!IsLogged(playerid) || Player[playerid][pMutedUntil] > gettime()) return;
    SvAttachSpeakerToStream(gVoiceStream[playerid], playerid);
}

public SV_VOID:OnPlayerActivationKeyRelease(SV_UINT:playerid, SV_UINT:keyid)
{
    if (keyid != VOICE_KEY || playerid >= MAX_PLAYERS || gVoiceStream[playerid] == SV_NULL) return;
    SvDetachSpeakerFromStream(gVoiceStream[playerid], playerid);
}
