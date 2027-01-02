#include <Logic/StdAfx.h>

#include <rva.h>

#include <Logic/UserLogic.h>

#include <Gruntz/ActId.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/SerialArchive.h>
#include <Wap/Dynamic.h>
#include <Wwd/Archiver.h>
#include <ZTools/PTree.h>
#include <ZTools/ZDArray.h>

#include <strstrea.h>

RVA_DYNINIT(0x0016e690, 0xa, g_actIds)
RVA_DYNINIT(0x0016e6a0, 0x26, g_actIds)
RVA_DYNINIT(0x0016e6d0, 0xe, g_actIds)
RVA_DYNINIT(0x0016e6e0, 0x3e, g_actIds)
DATA(0x002bf620)
zSymTab<i32> g_actIds(zPtrColl::passive);

RVA_DYNINIT(0x0016e720, 0xa, g_actNames)
RVA_DYNINIT(0x0016e730, 0x51, g_actNames)
RVA_DYNINIT(0x0016e790, 0xe, g_actNames)
RVA_DYNINIT(0x0016e7a0, 0x48, g_actNames)
DATA(0x002bf650)
zDArray<CString> g_actNames(ACT_ID_FIRST, ACT_ID_LAST);
DATA(0x0021aea8)
i32 g_nextActId = ACT_ID_FIRST;
DATA(0x002bf674)
b32 g_logicTypesRegistered = false;

RVA(0x0016e7f0, 0x1cf)
b32 CUserLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD: {

            i32 len;
            ar->Read(&len, sizeof(len));
            char* buf = new char[len];
            ar->Read(buf, len);
            istrstream accum(buf, len);
            accum >> m_actBits;
            delete[] buf;
            ar->Read(&m_gatedCallbackCode, sizeof(m_gatedCallbackCode));
            ar->Read(&m_unusedTwo, sizeof(m_unusedTwo));
            ar->Read(&g_logicTypesRegistered, sizeof(g_logicTypesRegistered));
            ar->Read(&m_previousAnimationActId, sizeof(m_previousAnimationActId));
            // proven: the payload of Archive is a long; the engine passes the object in it.
            CDynamic* dynamic = reinterpret_cast<CDynamic*>(object);
            m_logicObject = dynamic;
            m_object = static_cast<CSprite*>(dynamic);
            m_logicRecord = dynamic->GetLogicRecord();
            ClearCallbacks();

            break;
        }
        case SERIAL_SAVE: {

            char buf[0x100];
            ostrstream accum(buf, 0x100);
            accum << m_actBits;
            i32 len = accum.pcount();
            ar->Write(&len, sizeof(len));
            ar->Write(accum.str(), len);
            ar->Write(&m_gatedCallbackCode, sizeof(m_gatedCallbackCode));
            ar->Write(&m_unusedTwo, sizeof(m_unusedTwo));
            ar->Write(&g_logicTypesRegistered, sizeof(g_logicTypesRegistered));
            ar->Write(&m_previousAnimationActId, sizeof(m_previousAnimationActId));

            break;
        }
    }
    return true;
}

RVA_COMPGEN(0x0016e9c0, 0x45, ??_G?$zSymTab@H@@UAEPAXI@Z)
RVA_COMPGEN(0x0016ea10, 0x1, ?dtf@?$zSymTab@H@@CAXPAH@Z)

RVA_COMPGEN(0x0016ea20, 0x51, ??_G?$zDArray@VCString@@@@UAEPAXI@Z)
