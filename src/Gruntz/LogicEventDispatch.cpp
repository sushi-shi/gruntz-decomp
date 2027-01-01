#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/LogicEventDispatch.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Io/FileMem.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <ZTools/PTree.h>
#include <ZTools/ZDArray.h>

#include <strstrea.h>

RVA(0x0016e4c0, 0xf)
i32 LogicHit(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Hit();
}

RVA(0x0016e4d0, 0xf)
i32 DispatchLogicAttack(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Attack();
}

RVA(0x0016e4e0, 0xf)
i32 LogicBump(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Bump();
}

RVA(0x0016e4f0, 0x19b)
i32 DispatchLogicEvent(CUserLogic* ar) {
    CString* entry = &g_typeColl[ar->m_logicRecord->EventCode()];
    ar->StepBehavior(entry->GetBuffer(0));
    ar->ProcessState(ar->m_logicRecord->EventCode());

    entry = &g_typeColl[ar->m_logicRecord->EventCode()];
    ar->FinalizeStep(entry->GetBuffer(0));
    return 1;
}

RVA_DYNINIT(0x0016e690, 0xa, g_buteTree)
RVA_DYNINIT(0x0016e6a0, 0x26, g_buteTree)
RVA_DYNINIT(0x0016e6d0, 0xe, g_buteTree)
RVA_DYNINIT(0x0016e6e0, 0x3e, g_buteTree)
DATA(0x002bf620)
zSymTab<i32> g_buteTree(zPtrColl::PASSIVE);

RVA_DYNINIT(0x0016e720, 0xa, g_typeColl)
RVA_DYNINIT(0x0016e730, 0x51, g_typeColl)
RVA_DYNINIT(0x0016e790, 0xe, g_typeColl)
RVA_DYNINIT(0x0016e7a0, 0x48, g_typeColl)
DATA(0x002bf650)
zDArray<CString> g_typeColl(0x7d0, 0x7da);
DATA(0x0021aea8)
i32 g_typeCounter = ACT_ID_FIRST;
DATA(0x002bf674)
b32 g_logicTypesRegistered = false;

RVA(0x0016e7f0, 0x1cf)
i32 CUserLogic::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return 0;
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
            ar->Read(&m_reserved2c, sizeof(m_reserved2c));
            ar->Read(&g_logicTypesRegistered, sizeof(g_logicTypesRegistered));
            ar->Read(&m_previousAnimationActId, sizeof(m_previousAnimationActId));
            // proven: the payload of Archive is a long; the engine passes the object in it.
            CDynamic* dynamic = reinterpret_cast<CDynamic*>(object);
            m_logicObject = dynamic;
            m_object = static_cast<CSprite*>(dynamic);
            m_logicRecord = dynamic->GetLogicRecord();
            m_deferredCallback = NULL;
            m_gatedCallback = NULL;
            m_gatedCallbackCode = IDX(ACT_NONE);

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
            ar->Write(&m_reserved2c, sizeof(m_reserved2c));
            ar->Write(&g_logicTypesRegistered, sizeof(g_logicTypesRegistered));
            ar->Write(&m_previousAnimationActId, sizeof(m_previousAnimationActId));

            break;
        }
    }
    return 1;
}

RVA_COMPGEN(0x0016e9c0, 0x45, ??_G?$zSymTab@H@@UAEPAXI@Z)
RVA_COMPGEN(0x0016ea10, 0x1, ?dtf@?$zSymTab@H@@CAXPAH@Z)

RVA_COMPGEN(0x0016ea20, 0x51, ??_G?$zDArray@VCString@@@@UAEPAXI@Z)
