#ifndef GRUNTZ_GRUNTZ_LOGICRECORDHANDLER_H
#define GRUNTZ_GRUNTZ_LOGICRECORDHANDLER_H

#include <DDrawMgr/Logic.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>

#define LOGIC_RECORD_DISPATCH(LEAF)                                                                \
    CLogic* record = owner->GetLogicRecord();                                                      \
    switch (record->LogicEvent()) {                                                                \
        case ACT_UNINITIALISED: {                                                                  \
            record->SetLogicEvent(ACT_LIVE);                                                       \
            CUserLogic* sub = new LEAF(owner);                                                     \
            sub->Create();                                                                         \
            record->m_userLogic = sub;                                                             \
            break;                                                                                 \
        }                                                                                          \
        case ACT_OBJECT_REMOVED:                                                                   \
            record->UserLogic()->Term();                                                           \
            break;                                                                                 \
        case ACT_LEAVE_ACTIVE_REGION:                                                              \
            record->UserLogic()->Deactivate();                                                     \
            break;                                                                                 \
        case ACT_PREPARE_SAVE:                                                                     \
            record->UserLogic()->ArchivePreSave();                                                 \
            break;                                                                                 \
        case ACT_AFTER_LOAD_REFERENCES:                                                            \
            record->UserLogic()->ArchivePostLoad();                                                \
            break;                                                                                 \
        case ACT_AFTER_LOAD:                                                                       \
            record->UserLogic()->ArchiveLoad();                                                    \
            break;                                                                                 \
        case ACT_AFTER_SAVE:                                                                       \
            record->UserLogic()->ArchiveSave();                                                    \
            break;                                                                                 \
        case ACT_LIVE:                                                                             \
            break;                                                                                 \
        default:                                                                                   \
            DispatchLogicEvent(record->UserLogic());                                               \
            break;                                                                                 \
    }                                                                                              \
    return 1;

#endif // GRUNTZ_GRUNTZ_LOGICRECORDHANDLER_H
