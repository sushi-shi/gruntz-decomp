#ifndef GRUNTZ_CHATMGR_H
#define GRUNTZ_CHATMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_FLAGS_BEGIN(GameTextFlags, i32)
    GAME_TEXT_FLAGS_NONE = 0,
    GAME_TEXT_PREPEND = 0x02,
    GAME_TEXT_CLEAR_EXISTING = 0x04,
    GAME_TEXT_COLORED = 0x10,
    GAME_TEXT_SHADOW = 0x20
GZ_ENUM_FLAGS_END(GameTextFlags, i32)
GZ_ENUM_FLAGS_OPS(GameTextFlags)

// The tint argument of a text without GAME_TEXT_COLORED.
GZ_ENUM_CONST_BEGIN(GameTextTint)
    GAME_TEXT_NO_TINT = 17
GZ_ENUM_CONST_END(GameTextTint)

class CChatMgr {
public:
    CChatMgr() {
        m_unusedMoved = false;
        m_inputActive = false;
        m_arialFont = NULL;
        m_trainingFont = NULL;
    }

    CPtrList m_messages;
    b32 Init(unsigned long messageHoldMs, unsigned long crowdedMessageHoldMs);
    void RemoveAll();
    void Term();
    b32 AddString(
        const char* messageText,
        GZ_ENUM_PARAM(GameTextFlags, unsigned long) flags,
        u32 colorTint
    );
    void Update(unsigned long deltaMs);

    b32 OnChar(i32 charCode, long keyData);

    RVA(0x00020ef0, 0x20)
    CString GetCurInput() {
        return m_inputText;
    }
    void EndInput();
    RVA(0x00085f40, 0x56)
    ~CChatMgr() {
        Term();
    }

    b32 DrawMessages(i32 maxMessages, HDC hdc, RECT* bounds, UINT format);

    b32 DrawCursor(HDC hdc, RECT* rect);

    b32 RenderInputText(HDC hdc, i32 maxWidth, RECT* rect);
    b32 DrawString(const char* text, HDC hdc, RECT* rect, UINT format);
    b32 DrawCenteredString(
        CString* sourceText,
        HDC hdc,
        RECT* bounds,
        b32 useMessageFont,
        i32 red,
        i32 green,
        i32 blue,
        b32 drawShadow,
        i32 shadowOffsetX,
        i32 shadowOffsetY
    );

    CString m_inputText;
    u32 m_messageElapsedMs;
    u32 m_messageHoldMs;
    u32 m_crowdedMessageHoldMs;
    i32 m_inputElapsedMs;
    b32 m_inputActive;
    b32 m_unusedMoved;
    HFONT m_arialFont;
    HFONT m_trainingFont;
    HFONT m_messageFont;
};

struct GameTextMessage {
    GameTextFlags m_flags;
    i32 m_colorTint;
    CString m_text;
};

#endif // GRUNTZ_CHATMGR_H
