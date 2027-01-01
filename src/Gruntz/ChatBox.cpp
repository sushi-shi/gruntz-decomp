#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ChatBox.h>

#include <ButeMgr/ButeMgr.h>
#include <CryptMgr/BitStreamBlowfish.h>
#include <CryptMgr/Blowfish.h>
#include <DDrawMgr/DDSurface.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/Sprite.h>
#include <Image/CImage.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/VirtPage.h>

#include <ddraw.h>
#include <string.h>
#include <strstrea.h>

RVA(0x000204e0, 0x19)
b32 CGruntzChatBox::Init(CWap* world, CChatMgr* gameText) {
    m_world = world;
    m_gameText = gameText;
    m_attached = true;
    return true;
}

RVA(0x00020510, 0x8)
void CGruntzChatBox::Term() {
    m_attached = false;
}

RVA(0x00020530, 0x61)
void CGruntzChatBox::SetPos(i32 layout) {
    m_layout = static_cast<ChatBoxLayout>(layout);

    if (layout == CHATBOX_WITH_RIGHT_STATUSBAR || layout == CHATBOX_WITH_HIDDEN_STATUSBAR) {
        m_originX = 0;
        m_originY = g_pGruntzMgr->GetModeSize().cy - 66;
    } else if (layout == CHATBOX_WITH_LEFT_STATUSBAR) {
        m_originX = 160;
        m_originY = g_pGruntzMgr->GetModeSize().cy - 66;
    }
    m_gameText->m_unusedMoved = true;
}

RVA(0x000205c0, 0x741)
void CGruntzChatBox::OnChar(i32 charCode, long keyData) {
    if (!m_gameText->OnChar(charCode, keyData)) {
        return;
    }

    if (g_pGruntzMgr->GetCurrentState()->GetType() == GAMESTATE_MULTI) {
        CMulti* multi = static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState());
        // The temporary shares m_inputText storage. Broadcasting can modify that buffer
        // without CString copy-on-write or updating its cached length.
        char* input = const_cast<char*>(static_cast<const char*>(m_gameText->GetCurInput()));
        multi->SendChatMessage(input, true, true, NULL);
    } else {
        if (m_gameText->GetCurInput().Left(17).CompareNoCase("Enable Cheatzfile") == 0) {
            CString args = m_gameText->GetCurInput();
            args = args.Right(args.GetLength() - 18);
            i32 length = args.GetLength();
            i32 split = args.Find(' ');
            if (split != -1) {
                CString resourceName = args.Left(split);
                CString key = args.Right(length - split - 1);
                CString text;
                text.Format("STATEZ_CREDITZ_PALETTEZ_%s", static_cast<const char*>(resourceName));

                CRezItm* source = g_pGruntzMgr->GetRezMgr()->GetRezFromPath(
                    static_cast<const char*>(text),
                    REZ_TAG_TXT
                );
                CButeMgr bute;
                bute.Init();
                bool parsed = bute.Parse(source, static_cast<const char*>(key));

                if (parsed) {
                    CString noText = "";
                    CString code;
                    i32 enabled = 0;
                    i32 count = bute.GetInt("Cheatz", "NumCheatz", 0);
                    for (i32 i = 1; i <= count; i++) {
                        text.Format("Cheat%i", i);
                        if (!bute.Exist(text, NULL)) {
                            continue;
                        }
                        code = bute.GetString(text, "Text", noText);
                        if (code.IsEmpty()) {
                            continue;
                        }
                        if (bute.GetInt(text, "NonCheat", 0) == 1) {
                            if (g_pGruntzMgr->GetCheatMgr()->AddNonCheat(
                                    static_cast<const char*>(code),
                                    bute.GetInt(text, "Value", IDX(CHEAT_KEVIN_LAMBERT))
                                )) {
                                enabled++;
                            }
                        } else {
                            if (g_pGruntzMgr->GetCheatMgr()->SetCheat(
                                    static_cast<const char*>(code),
                                    bute.GetInt(text, "Value", IDX(CHEAT_KEVIN_LAMBERT)),
                                    0
                                )) {
                                enabled++;
                            }
                        }
                    }
                    if (enabled > 0) {
                        text.Format(
                            "Congratulations!  You have just enabled %d new cheats!\n",
                            enabled
                        );
                        g_pGruntzMgr->AddChatText(static_cast<const char*>(text));
                    }
                }
            }
        } else {
            g_pGruntzMgr->GetCheatMgr()->TryCheat(m_gameText->GetCurInput());
        }
    }
    m_gameText->EndInput();
    m_inputActive = false;
}

RVA(0x00020f40, 0x188)
b32 CGruntzChatBox::Draw(CVirtPage* target) {
    if (!m_inputActive) {
        return true;
    }

    CDirectDrawSurface* surface = target->GetSurface();
    if (!surface) {
        return false;
    }

    CImageSet* imageSet = m_world->FindImageSet("GAME_CHATBOX");
    if (!imageSet) {
        return false;
    }

    if (m_layout == CHATBOX_WITH_HIDDEN_STATUSBAR) {
        CImage* frame = IMAGE_SET_FRAME_AT_UNCHECKED(imageSet, imageSet->GetMaxIndex());
        if (!frame) {
            return false;
        }
        frame->RenderFrame(target, m_originX + 320, m_originY + 32, 0);
    } else {
        CImage* frame = IMAGE_SET_FRAME_AT_UNCHECKED(imageSet, imageSet->GetMinIndex());
        if (!frame) {
            return false;
        }
        frame->RenderFrame(target, m_originX + 240, m_originY + 32, 0);
    }

    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (!hdc) {
        return true;
    }
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkColor(hdc, RGB(0, 0, 0));

    if (m_layout == CHATBOX_WITH_HIDDEN_STATUSBAR) {
        CRect rect(m_originX + 76, m_originY + 43, m_originX + 615, m_originY + 55);
        m_gameText->RenderInputText(hdc, 539, &rect);
    } else {
        CRect rect(m_originX + 76, m_originY + 43, m_originX + 455, m_originY + 55);
        m_gameText->RenderInputText(hdc, 379, &rect);
    }
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    return true;
}

RVA(0x00021140, 0xda)
b32 CGruntzChatBox::HitTest(i32 x, i32 y) {
    if (m_inputActive) {
        if (m_layout == CHATBOX_WITH_HIDDEN_STATUSBAR) {
            if ((x < 64 && y >= g_pGruntzMgr->GetModeSize().cy - 64)
                || (x > 64 && y >= g_pGruntzMgr->GetModeSize().cy - 32)) {
                return true;
            }
        } else {
            // Retail bug: the left part is not moved by m_originX as the right one is. With the
            // status bar on the left a click on the face in the chat box goes through to the
            // level.
            if ((x < 64 && y >= g_pGruntzMgr->GetModeSize().cy - 64)
                || (x > m_originX + 64 && x < m_originX + 480
                    && y >= g_pGruntzMgr->GetModeSize().cy - 32)) {
                return true;
            }
        }
    }
    return false;
}

// @identity-TODO: an external function that pops one dword and ignores its receiver.
// No caller, address-taker or operand survives to say what it answers.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00021260, 0x8)
i32 CGruntzChatBox::Update(unsigned long) {
    return 1;
}

RVA_COMPGEN(0x000212e0, 0x1e, ??_GzPTree@@MAEPAXI@Z)

RVA_COMPGEN(0x00021310, 0x70, ??1zPTree@@MAE@XZ)
RVA_COMPGEN(0x00021570, 0x70, ??1?$zSymTab@V?$zSymTab@VCSymTabItem@CButeMgr@@@@@@UAE@XZ)
RVA_COMPGEN(0x00021600, 0x8, ??_EzPTree@@O7AEPAXI@Z)
