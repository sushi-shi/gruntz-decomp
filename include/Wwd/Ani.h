#ifndef GRUNTZ_WWD_ANI_H
#define GRUNTZ_WWD_ANI_H

#include <rva.h>

#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/Object.h>
#include <Wwd/AniFrameRecord.h>

class CRezItm;

struct CAniSource {
    // @identity-TODO: the frame records follow the header; neither retained span
    // is interpreted by the ANI readers.
    char m_pad00[0x8];
    i32 m_flags;
    i32 m_recordCount;

    u32 m_nameLengthBytes;
    char m_pad14[0xc];
};

// @identity-TODO: the original class spelling is not established.
class CAni : public CObject {
public:
    CAni() {
        m_flags = 0;
        m_name = NULL;
    }
    RVA(0x00152e30, 0x53)
    virtual ~CAni() OVERRIDE {
        DeleteAll();
    }
    inline CAniFrameRecord* RecordAt(i32 index) const;
    i32 Build(CSoundMgr* soundRegistry, u8* data, i32 flags);
    i32 LoadResource(CSoundMgr* soundRegistry, CRezItm* entry, i32 flags);
    i32 LoadFile(CSoundMgr* soundRegistry, const char* filename, i32 unused);

    void DeleteAll();

    i32 GetDurationMs() const {
        return m_durationMs;
    }

    i32 m_flags;
    CObArray m_records;
    char* m_name;
    float m_durationScale;
    i32 m_durationMs;
};

#endif // GRUNTZ_WWD_ANI_H
