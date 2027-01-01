#ifndef GRUNTZ_GRUNTZ_CHATBOXOWNER_H
#define GRUNTZ_GRUNTZ_CHATBOXOWNER_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_BEGIN(ChatBoxLayout)
    CHATBOX_WITH_RIGHT_STATUSBAR = 1,
    CHATBOX_WITH_LEFT_STATUSBAR = 2,
    CHATBOX_WITH_HIDDEN_STATUSBAR = 3
GZ_ENUM_END(ChatBoxLayout)

class CWap;
class CVirtPage;

class CChatMgr;

class CGruntzChatBox {
public:
    CGruntzChatBox() {
        m_world = NULL;
        m_gameText = NULL;
        m_attached = false;
        m_inputActive = false;
        m_originX = 0;
        m_originY = 0;
        m_layout = CHATBOX_WITH_RIGHT_STATUSBAR;
    }
    ~CGruntzChatBox() {
        Term();
    }

    b32 Init(CWap* world, CChatMgr* gameText);

    b32 IsInputActive() const {
        return m_inputActive;
    }
    void SetInputActive(b32 active) {
        m_inputActive = active;
    }

    void Term();

    void SetPos(i32 layout);

    b32 HitTest(i32 x, i32 y);

    void OnChar(i32 charCode, long keyData);

    b32 Draw(CVirtPage* target);

    i32 Update(unsigned long);

    i32 m_originX;
    i32 m_originY;
    ChatBoxLayout m_layout;
    b32 m_attached;
    b32 m_inputActive;
    CChatMgr* m_gameText;

    CWap* m_world;
};

#endif // GRUNTZ_GRUNTZ_CHATBOXOWNER_H
