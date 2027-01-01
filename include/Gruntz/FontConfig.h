#ifndef GRUNTZ_GRUNTZ_FONTCONFIG_H
#define GRUNTZ_GRUNTZ_FONTCONFIG_H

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

class CChatMgr {
public:
    CChatMgr() {
        m_reserved34 = 0;
        m_inputActive = false;
        m_arialFont = NULL;
        m_trainingFont = NULL;
    }

    CPtrList m_messages;
    i32 Initialize(i32 messageHoldMs, i32 crowdedMessageHoldMs);
    void RemoveAll();
    void Term();
    i32 AddMessage(const char* messageText, GZ_ENUM_PARAM(GameTextFlags, i32) flags, i32 colorTint);
    void Update(unsigned long deltaMs);

    i32 OnChar(i32 charCode, long keyData);

    RVA(0x00020ef0, 0x20)
    CString GetInputText() {
        return m_inputText;
    }
    void EndInput();
    RVA(0x00085f40, 0x56)
    ~CChatMgr() {
        Term();
    }

    i32 DrawMessages(i32 maxMessages, HDC hdc, RECT* bounds, UINT format);

    i32 DrawCursor(HDC hdc, RECT* rect);

    i32 RenderInputText(HDC hdc, i32 maxWidth, RECT* rect);
    i32 DrawString(const char* text, HDC hdc, RECT* rect, UINT format);
    i32 DrawCenteredText(
        const CString* sourceText,
        HDC hdc,
        RECT* bounds,
        i32 useMessageFont,
        i32 red,
        i32 green,
        i32 blue,
        i32 drawShadow,
        i32 shadowOffsetX,
        i32 shadowOffsetY
    );

    CString m_inputText;
    u32 m_messageElapsedMs;
    u32 m_messageHoldMs;
    u32 m_crowdedMessageHoldMs;
    i32 m_inputElapsedMs;
    b32 m_inputActive;
    i32 m_reserved34; // set 1 with chat origin; never read
    HFONT m_arialFont;
    HFONT m_trainingFont;
    HFONT m_messageFont;
};

extern i32 g_inputCaretOffsetX;
extern i32 g_caretBlinkRemainingMs;
extern b32 g_caretBlinkOn;
extern i32 g_inputTextDrawFormat;

struct GameTextMessage {
    GameTextFlags m_flags;
    i32 m_colorTint;
    CString m_text;
};

#endif // GRUNTZ_GRUNTZ_FONTCONFIG_H
