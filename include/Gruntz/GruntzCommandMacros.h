#ifndef GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H
#define GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H

#include <Enums.h>

// Commands CGruntzMgr posts and no dispatcher handles.
GZ_ENUM_CONST_BEGIN(UnhandledCommandId)
    CMD_PLAY_RACING = 0x8025,
    CMD_GOTO_POSITION = 0x805c,
    CMD_ADD_PLAYER = 0x80b1,
    CMD_MENU_PLAYER = 0x80b6,
    CMD_WARP_POSITION = 0x80ca
GZ_ENUM_CONST_END(UnhandledCommandId)

// Cheat: the item becomes the mouse cursor, to be dropped on a grunt.
#define GIVE_ITEM(item, message)                                                                   \
    {                                                                                              \
        CPlay* play = FindPlayState();                                                             \
        if (!play) {                                                                               \
            return false;                                                                          \
        }                                                                                          \
        play->SelectCursor(IDX(item));                                                             \
        World()->SoundRegistry()->PlaySound("GAME_MAJORCHEAT");                                    \
        AddChatText(message);                                                                      \
        return true;                                                                               \
    }

// Cheat: the one selected grunt takes the powerup.
#define GIVE_POWERUP(powerup, message)                                                             \
    {                                                                                              \
        if (!FindPlayState()) {                                                                    \
            return false;                                                                          \
        }                                                                                          \
        CGrunt* selected = m_triggerMgr->SoleSelectedGrunt();                                      \
        if (!selected) {                                                                           \
            return false;                                                                          \
        }                                                                                          \
        if (selected->GetPlayerIndex() != g_curPlayer) {                                           \
            return false;                                                                          \
        }                                                                                          \
        if (!m_triggerMgr->GivePickup(                                                             \
                selected->GetPlayerIndex(),                                                        \
                selected->GetUnitIndex(),                                                          \
                powerup,                                                                           \
                false,                                                                             \
                0,                                                                                 \
                true                                                                               \
            )) {                                                                                   \
            return false;                                                                          \
        }                                                                                          \
        World()->SoundRegistry()->PlaySound("GAME_MAJORCHEAT");                                    \
        AddChatText(message);                                                                      \
        return true;                                                                               \
    }

// Cheat: the one selected grunt casts the spell.
#define CAST_SPELL(spell, message)                                                                 \
    {                                                                                              \
        if (!FindPlayState()) {                                                                    \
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
        World()->SoundRegistry()->PlaySound("GAME_MAJORCHEAT");                                    \
        AddChatText(message);                                                                      \
        return true;                                                                               \
    }

#define WARP_TO_LEVEL(level, errorDetail)                                                          \
    {                                                                                              \
        m_gameMode = GAMEMODE_QUESTZ;                                                              \
        m_strWorldFile.Empty();                                                                    \
        if (!SetGameLevel(level, false, 1)) {                                                      \
            ReportError(IDX(IDS_SET_GAME_STATE), errorDetail);                                     \
        }                                                                                          \
        return true;                                                                               \
    }

// The menu's music stops and its cursor hides while a movie plays.
#define PLAY_MOVIE(movie)                                                                          \
    {                                                                                              \
        CMenuState* menu = NULL;                                                                   \
        GameStateId state = static_cast<GameStateId>(m_curState->GetType());                       \
        if (state == GAMESTATE_MENU) {                                                             \
            menu = static_cast<CMenuState*>(m_curState);                                           \
            static_cast<CMenuState*>(m_curState)->StopLoopingMusic();                              \
            while (ShowCursor(false) >= 0) {                                                       \
            }                                                                                      \
        }                                                                                          \
        PlayMovie(IDX(movie));                                                                     \
        if (menu) {                                                                                \
            menu->StartLoopingMusic();                                                             \
            while (ShowCursor(true) < 0) {                                                         \
            }                                                                                      \
        }                                                                                          \
        return true;                                                                               \
    }

#define PLAY_MOVIE_KEEP_CURSOR(movie)                                                              \
    {                                                                                              \
        CMenuState* menu = NULL;                                                                   \
        GameStateId state = static_cast<GameStateId>(m_curState->GetType());                       \
        if (state == GAMESTATE_MENU) {                                                             \
            menu = static_cast<CMenuState*>(m_curState);                                           \
            static_cast<CMenuState*>(m_curState)->StopLoopingMusic();                              \
        }                                                                                          \
        PlayMovie(IDX(movie));                                                                     \
        if (menu) {                                                                                \
            menu->StartLoopingMusic();                                                             \
        }                                                                                          \
        return true;                                                                               \
    }

#endif // GRUNTZ_GRUNTZ_GRUNTZCOMMANDMACROS_H
