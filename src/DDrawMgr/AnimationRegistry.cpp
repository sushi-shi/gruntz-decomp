#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/SoundCueRegistry.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>

#include <stdio.h>
#include <string.h>

RVA(0x00152640, 0x6)
i32 CAniMgr::IsReady() {
    return 1;
}
RVA(0x00152650, 0x5)
void CAniMgr::Unload() {
    ClearAnimations();
}

RVA(0x00152660, 0xb2)
void CAniMgr::RemoveAnimation(CAni* target) {
    if (target == NULL) {
        return;
    }
    POSITION pos = m_animations.GetStartPosition();
    CString key;
    CAni* animation = NULL;
    while (pos != NULL) {
        MapGetNext(m_animations, pos, key, animation);
        if (target == animation) {
            m_animations.RemoveKey(key);
            delete target;
            return;
        }
    }
}

RVA(0x00152720, 0xa2)
void CAniMgr::ClearAnimations() {
    POSITION pos = m_animations.GetStartPosition();
    CString key;
    CAni* animation = NULL;
    if (pos != NULL) {
        do {
            MapGetNext(m_animations, pos, key, animation);
            if (animation != NULL) {
                delete animation;
            }
        } while (pos != NULL);
    }
    m_animations.RemoveAll();
}

RVA(0x001527d0, 0xf8)
i32 CAniMgr::RemoveWithPrefix(const char* prefix, const char* separator) {
    CString match(prefix);
    match += separator;
    i32 prefixLength = match.GetLength();
    CString key;
    CAni* animation = NULL;
    POSITION pos = m_animations.GetStartPosition();
    i32 removedCount = 0;
    while (pos != NULL) {
        MapGetNext(m_animations, pos, key, animation);
        if (strncmp(key, match, prefixLength) == 0) {
            m_animations.RemoveKey(key);
            if (animation != NULL) {
                delete animation;
            }
            ++removedCount;
        }
    }
    return removedCount;
}

RVA(0x001528d0, 0xdd)
CAni* CAniMgr::LoadAnimationFromSource(const char* key, CRezItm* source) {
    CAni* animation = new CAni;
    if (animation == NULL) {
        return NULL;
    }
    if (animation->LoadResource(GetWorld()->SoundRegistry(), source, 0) == 0) {

        delete animation;
        return NULL;
    }
    RegisterAnimation(animation, key);
    return animation;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001529b0, 0xdd)
CAni* CAniMgr::LoadAnimationFromFile(const char* key, const char* path) {
    CAni* animation = new CAni;
    if (animation == NULL) {
        return NULL;
    }
    if (animation->LoadFile(GetWorld()->SoundRegistry(), path, 0) == 0) {

        delete animation;
        return NULL;
    }
    RegisterAnimation(animation, key);
    return animation;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00152a90, 0x17)
CAni* CAniMgr::LoadNamedAnimation(CRezItm* source) {
    if (source == NULL) {
        return NULL;
    }
    return LoadAnimationFromSource(source->GetName(), source);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00152ab0, 0x16)
void CAniMgr::AddAnimation(CAni* animation, const char* key) {
    RegisterAnimation(animation, key);
}

RVA(0x00152ad0, 0x17f)
i32 CAniMgr::LoadFromTree(CRezDir* tree, const char* prefix, const char* separator) {
    i32 loadedCount = 0;
    char* keyBuffer = new char[0x100];
    if (keyBuffer == NULL) {
        return 0;
    }
    keyBuffer[0] = 0;
    CRezDir* node = static_cast<CRezDir*>(tree->GetFirstSubDir());
    while (node != NULL) {
        if (prefix != NULL && *prefix != 0) {
            sprintf(keyBuffer, "%s%s%s", prefix, separator, node->GetDirName());
        } else {
            strcpy(keyBuffer, node->GetDirName());
        }
        loadedCount += LoadFromTree(node, keyBuffer, separator);
        node = static_cast<CRezDir*>(tree->GetNextSubDir(node));
    }
    CRezTyp* group = tree->GetFirstType();
    if (group != NULL) {
        do {

            CRezItm* source = tree->GetFirstItem(group);
            while (source != NULL) {
                if (source->GetType() == REZ_TAG_ANI) {
                    if (prefix != NULL && *prefix != 0) {
                        sprintf(keyBuffer, "%s%s%s", prefix, separator, source->GetName());
                    } else {
                        strcpy(keyBuffer, source->GetName());
                    }
                    if (LoadAnimationFromSource(keyBuffer, source) != NULL) {
                        ++loadedCount;
                    }
                }
                source = tree->GetNextItem(source);
            }
            group = tree->GetNextType(group);
        } while (group != NULL);
    }
    delete[] keyBuffer;
    return loadedCount;
}

RVA(0x00152c50, 0xdc)
i32 CAniMgr::HasWithPrefix(const char* prefix) {
    i32 prefixLength = strlen(prefix);
    CString key;
    CAni* animation = NULL;
    POSITION pos = m_animations.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_animations, pos, key, animation);
        if (strncmp(key, prefix, prefixLength) == 0) {
            return 1;
        }
    }
    return 0;
}

RVA(0x00152d30, 0xd4)
CString CAniMgr::FindAnimationKey(CAni* target) {
    CString key;
    if (target == NULL) {
        return key;
    }
    CAni* animation = NULL;
    POSITION pos = m_animations.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_animations, pos, key, animation);
        if (animation == target) {
            return key;
        }
    }
    key.Empty();
    return key;
}

RVA_COMPGEN(0x00152e10, 0x1e, ??_GCAni@@UAEPAXI@Z)
RVA(0x00152e30, 0x53)
CAni::~CAni() {
    DeleteAll();
}
