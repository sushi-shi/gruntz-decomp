#ifndef GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H
#define GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H

#define PLAY_CUE(key)                                                                              \
    if (m_world->SoundRegistry()->IsSilent() == false) {                                           \
        SoundCue* cue = static_cast<SoundCue*>(m_world->SoundRegistry()->Lookup(key));             \
        if (cue) {                                                                                 \
            cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);                                 \
        }                                                                                          \
    }

// Cheat: the item becomes the mouse cursor, to be dropped on a grunt.
#define GIVE_ITEM(item, message)                                                                   \
    {                                                                                              \
        CPlay* play = PickPlayOrPausedState();                                                     \
        if (!play) {                                                                               \
            return false;                                                                          \
        }                                                                                          \
        play->SelectCursor(IDX(item));                                                             \
        PLAY_CUE("GAME_MAJORCHEAT");                                                               \
        AppendChatMessage(message);                                                                \
        return true;                                                                               \
    }

// Cheat: the one selected grunt takes the powerup.
#define GIVE_POWERUP(powerup, message)                                                             \
    {                                                                                              \
        if (!PickPlayOrPausedState()) {                                                            \
            return false;                                                                          \
        }                                                                                          \
        CGrunt* selected = m_triggerMgr->SoleSelectedGrunt();                                      \
        if (!selected) {                                                                           \
            return false;                                                                          \
        }                                                                                          \
        if (selected->GetPlayerIndex() != g_curPlayer) {                                           \
            return false;                                                                          \
        }                                                                                          \
        CGrunt* grunt =                                                                            \
            m_triggerMgr->UnitAt(selected->GetPlayerIndex(), selected->GetUnitIndex());            \
        b32 taken = (grunt && grunt->IsEntranceCommitted())                                        \
                        ? grunt->BeginPickupAnimation(powerup, 0, 0, 0, 1)                         \
                        : 0;                                                                       \
        if (!taken) {                                                                              \
            return false;                                                                          \
        }                                                                                          \
        PLAY_CUE("GAME_MAJORCHEAT");                                                               \
        AppendChatMessage(message);                                                                \
        return true;                                                                               \
    }

// Cheat: the one selected grunt casts the spell.
#define CAST_SPELL(spell, message)                                                                 \
    {                                                                                              \
        if (!PickPlayOrPausedState()) {                                                            \
            return false;                                                                          \
        }                                                                                          \
        CGrunt* selected = m_triggerMgr->SoleSelectedGrunt();                                      \
        if (!selected) {                                                                           \
            return false;                                                                          \
        }                                                                                          \
        if (selected->GetPlayerIndex() != g_curPlayer) {                                           \
            return false;                                                                          \
        }                                                                                          \
        if (!selected->CastSpell(IDX(spell))) {                                                    \
            return false;                                                                          \
        }                                                                                          \
        PLAY_CUE("GAME_MAJORCHEAT");                                                               \
        AppendChatMessage(message);                                                                \
        return true;                                                                               \
    }

#define WARP_TO_LEVEL(level, errorDetail)                                                          \
    {                                                                                              \
        m_gameMode = GAMEMODE_QUESTZ;                                                              \
        m_strWorldFile.Empty();                                                                    \
        if (!LoadLevel(level, false, 1)) {                                                         \
            ReportError(IDX(IDS_SET_GAME_STATE), errorDetail);                                     \
        }                                                                                          \
        return true;                                                                               \
    }

// The menu's music stops and its cursor hides while a movie plays.
#define PLAY_MOVIE(movie)                                                                          \
    {                                                                                              \
        CMenuState* menu = NULL;                                                                   \
        GameStateId state = m_curState->GetStateId();                                              \
        if (state == GAMESTATE_MENU) {                                                             \
            menu = static_cast<CMenuState*>(m_curState);                                           \
            static_cast<CMenuState*>(m_curState)->StopMusicChain();                                \
            while (ShowCursor(false) >= 0) {                                                       \
            }                                                                                      \
        }                                                                                          \
        PlayMovieEntry(IDX(movie));                                                                \
        if (menu) {                                                                                \
            menu->StartMusic();                                                                    \
            while (ShowCursor(true) < 0) {                                                         \
            }                                                                                      \
        }                                                                                          \
        return true;                                                                               \
    }

#define PLAY_MOVIE_KEEP_CURSOR(movie)                                                              \
    {                                                                                              \
        CMenuState* menu = NULL;                                                                   \
        GameStateId state = m_curState->GetStateId();                                              \
        if (state == GAMESTATE_MENU) {                                                             \
            menu = static_cast<CMenuState*>(m_curState);                                           \
            static_cast<CMenuState*>(m_curState)->StopMusicChain();                                \
        }                                                                                          \
        PlayMovieEntry(IDX(movie));                                                                \
        if (menu) {                                                                                \
            menu->StartMusic();                                                                    \
        }                                                                                          \
        return true;                                                                               \
    }

#endif // GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H
