#ifndef GRUNTZ_ANIMATIONREGISTRY_H
#define GRUNTZ_ANIMATIONREGISTRY_H

#include <rva.h>

#include <Ints.h>
#include <Wap32/WapObj.h>

class CAni;
class CRezDir;
class CRezItm;

class CAniMgr : public CWapObj {
public:
    CAniMgr(CWap* owner) : CWapObj(owner, 0, 0, CWapObj::NO_SEED) {}

    virtual i32 IsLoaded() OVERRIDE;
    virtual i32 IsReady() OVERRIDE;
    virtual void Unload() OVERRIDE;

    CAni* FindAnimation(const char* key);
    void RemoveAnimation(CAni* target);
    void ClearAnimations();
    i32 RemoveWithPrefix(const char* prefix, const char* separator);
    i32 HasWithPrefix(const char* prefix);
    CString FindAnimationKey(CAni* target);
    virtual ~CAniMgr() OVERRIDE;

    CAni* LoadAnimationFromSource(const char* key, CRezItm* source);
    CAni* LoadAnimationFromFile(const char* key, const char* path);
    CAni* LoadNamedAnimation(CRezItm* source);
    void AddAnimation(CAni* animation, const char* key);
    i32 LoadFromTree(CRezDir* tree, const char* prefix, const char* separator);

    CMapStringToPtr m_animations;

private:
    void RegisterAnimation(CAni* animation, const char* key) {
        m_animations[key] = animation;
    }
};

#endif // GRUNTZ_ANIMATIONREGISTRY_H
