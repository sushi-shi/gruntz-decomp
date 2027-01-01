#ifndef GRUNTZ_ANIMGR_H
#define GRUNTZ_ANIMGR_H

#include <rva.h>

#include <Ints.h>
#include <Wap32/WapObj.h>

class CAni;
class CRezDir;
class CRezItm;

class CAniMgr : public CWapObj {
public:
    CAniMgr(CWap* owner);

    virtual b32 IsValid() OVERRIDE;
    virtual b32 IsReady() OVERRIDE;
    virtual void Unload() OVERRIDE;

    RVA(0x0006b2a0, 0x23)
    CAni* FindAnimation(const char* key) {
        void* value = NULL;
        m_animations.Lookup(key, value);
        CAni* animation = static_cast<CAni*>(value);
        return animation;
    }
    void RemoveAnimation(CAni* target);
    void ClearAnimations();
    i32 RemoveWithPrefix(const char* prefix, const char* separator);
    b32 HasWithPrefix(const char* prefix);
    CString FindAnimationKey(CAni* target);
    virtual ~CAniMgr() OVERRIDE;

    CAni* LoadAnimationFromSource(const char* key, CRezItm* source);
    CAni* LoadAnimationFromFile(const char* key, const char* path);
    CAni* LoadNamedAnimation(CRezItm* source);
    void AddAnimation(CAni* animation, const char* key);
    i32 LoadFromTree(CRezDir* tree, const char* prefix, const char* separator);

    CMapStringToPtr m_animations;
};

#endif // GRUNTZ_ANIMGR_H
