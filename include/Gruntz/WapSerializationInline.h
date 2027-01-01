#ifndef GRUNTZ_WAPSERIALIZATIONINLINE_H
#define GRUNTZ_WAPSERIALIZATIONINLINE_H

#include <rva.h>

#include <Gruntz/AniMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/UserLogic.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap/Wap.h>

#include <string.h>

#define SERIAL_READ_OBJECT_REF(ar, world, field)                                                   \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        i32 id;                                                                                    \
        (ar)->Read(&id, sizeof(id));                                                               \
        (field) =                                                                                  \
            LookupSpriteObjectById((world)->GetDynamicMgr()->m_registeredGameObjectsById, id);     \
        if ((field) == NULL && id != 0) {                                                          \
            return false;                                                                          \
        }                                                                                          \
    } while (0)

#define SERIAL_WRITE_OBJECT_REF(ar, field)                                                         \
    do {                                                                                           \
        g_serialCounter++;                                                                         \
        i32 id = 0;                                                                                \
        if ((field) != NULL) {                                                                     \
            id = (field)->GetObjectId();                                                           \
        }                                                                                          \
        (ar)->Write(&id, sizeof(id));                                                              \
    } while (0)

RVA(0x00008c00, 0x152)
inline b32 CWapX::Archive(CArchiver* archive, i32 mode, u32 unusedTypeId, long object) {
    if (archive == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD: {
            char name[SERIAL_NAME_LEN];
            archive->Read(name, SERIAL_NAME_LEN);
            archive->Read(m_blob, sizeof(m_blob));
            // proven: the payload of Archive is a long; the engine passes the object in it.
            CDynamic* dynamic = reinterpret_cast<CDynamic*>(object);
            m_gameObject = dynamic;
            m_wwdObject = static_cast<CSprite*>(dynamic);
            m_ownerLogicRecord = dynamic->GetLogicRecord();
            if (strlen(name) == 0) {
                m_previousAnimation = NULL;
            } else {
                m_previousAnimation = m_ownerLogicRecord->GetWorld()->m_animRegistry->GetAni(name);
            }
            break;
        }
        case SERIAL_SAVE: {
            char name[SERIAL_NAME_LEN];
            memset(name, 0, sizeof(name));
            if (m_previousAnimation != NULL) {
                strcpy(
                    name,
                    m_ownerLogicRecord->GetWorld()->m_animRegistry->FindAnimationKey(
                        m_previousAnimation
                    )
                );
            }
            archive->Write(name, SERIAL_NAME_LEN);
            archive->Write(m_blob, sizeof(m_blob));
            break;
        }
    }
    return true;
}

#endif // GRUNTZ_WAPSERIALIZATIONINLINE_H
