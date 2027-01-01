#ifndef WAP32_CWAPOBJ_H
#define WAP32_CWAPOBJ_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <Wap32/Object.h>

#include <stddef.h>

GZ_ENUM_BEGIN(LoadableClassId)
    CLASSID_NONE = 0,
    CLASSID_RENDER_SURFACE = 1,
    CLASSID_FRONT_SURFACE = 2,
    CLASSID_RENDER_BUFFER = 3,
    CLASSID_WWD_SPRITE_OBJECT = 5,
    CLASSID_WWD_DOT_OBJECT = 6,
    CLASSID_LOGICRECORD = 9,
    CLASSID_WWD_DEFERRED_OBJECT = 0x16,
    CLASSID_WWD_CONTAINER_OBJECT = 0x1b,
    CLASSID_TRANSIENT_DRAW_ITEM = 8,
    CLASSID_TRANSIENT_PIXEL = 11,
    CLASSID_IMAGE = 10,
    CLASSID_IMAGE_SET = 14,

    CLASSID_DISPLAY_BUFFERS = 0xf,
    CLASSID_CHILDGROUP = 0x10,
    CLASSID_TRANSIENT_DRAW_LIST = 0x11,
    CLASSID_IMAGE_SET_REGISTRY = 0x12,
    CLASSID_LOGICRECORDREGISTRY = 0x13,
    CLASSID_PALETTE_REGISTRY = 0x14,
    CLASSID_PALETTE_RESOURCE = 0x15,
    CLASSID_GAMELEVEL = 0x19,
    CLASSID_LEVEL_PLANE = 0x1a,

    CLASSID_CALLBACKOBJ = 0x1c
GZ_ENUM_END(LoadableClassId)

GZ_ENUM_CONST_BEGIN(WapObjId)
    WAPOBJ_ID_NONE = -1
GZ_ENUM_CONST_END(WapObjId)

class CWap;

class CWapObj : public CObject {
public:
    RVA(0x00155700, 0x16)
    virtual b32 IsValid() {
        if (m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return true;
        }
        return false;
    }
    virtual b32 IsReady();
    virtual void Unload();
    RVA(0x00154a00, 0x3)
    virtual unsigned long GetType() {
        return CLASSID_NONE;
    }

    i32 m_id;
    i32 m_flags;
    CWap* m_world;

    virtual ~CWapObj() OVERRIDE {
        m_id = WAPOBJ_ID_NONE;
        m_flags = 0;
        m_world = NULL;
    }

    CWapObj() {
        m_world = NULL;
    }

    CWapObj(CWap* owner, i32 id, i32 flags);

    enum ENoSeed {
        NO_SEED
    };
    CWapObj(CWap* owner, i32 id, i32 flags, ENoSeed) {
        m_id = id;
        m_flags = flags;
        m_world = owner;
    }

    CWapObj(i32 id, CWap* owner) {
        m_id = id;
        m_flags = 0;
        m_world = owner;
    }

    void SetFlags(i32 flags) {
        m_flags = flags;
    }

    void AddFlags(i32 flags) {
        m_flags |= flags;
    }

    void ClearFlags(i32 flags) {
        m_flags &= ~flags;
    }

    CWap* GetWorld() const {
        return m_world;
    }
};

RVA(0x00155740, 0x1)
inline void CWapObj::Unload() {}

RVA(0x000d5da0, 0x6)
inline b32 CWapObj::IsReady() {
    return true;
}

#endif // WAP32_CWAPOBJ_H
