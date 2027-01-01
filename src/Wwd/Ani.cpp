#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/AniRecord.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniRecordView.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>

// The ten words that CAniFrameRecord::Parse reads in front of the cue names.
const i32 ANI_FRAME_RECORD_BYTES = 10 * sizeof(i16);

RVA(0x00165460, 0x156)
b32 CAni::Build(CSoundMgr* soundRegistry, u8* data, i32 flags) {
    m_flags = flags;
    m_durationScale = 1.0f;
    m_durationMs = 0;
    RecordBytes<CAniSource> source;
    source.m_bytes = data;
    CAniSource* header = source.m_rec;
    m_flags = header->m_flags | flags;
    data += sizeof(CAniSource);

    if (header->m_nameLengthBytes != 0) {
        m_name = new char[header->m_nameLengthBytes + 2];
        u32 i;
        for (i = 0; i < header->m_nameLengthBytes; i++) {
            m_name[i] = *data++;
        }
        m_name[i] = '\0';
    } else {
        m_name = NULL;
    }

    for (i32 recordIndex = 0; recordIndex < header->m_recordCount; recordIndex++) {
        CAniFrameRecord* record = new CAniFrameRecord;
        if (!record->Parse(soundRegistry, Span16(data))) {
            delete record;
            DeleteAll();
            return false;
        }
        m_records.Add(record);
        data += g_aniParsedCueListBytes + ANI_FRAME_RECORD_BYTES;
        m_durationMs += record->GetDurationMs();
    }
    return true;
}

RVA(0x001655c0, 0x53)
b32 CAni::LoadResource(CSoundMgr* soundRegistry, CRezItm* entry, i32 flags) {
    if (entry->GetType() != REZ_TAG_ANI) {
        return false;
    }
    m_flags = flags;
    u8* data = entry->Load();
    if (data == NULL) {
        return false;
    }
    b32 loaded = Build(soundRegistry, data, 0);
    entry->UnLoad();
    return loaded;
}

RVA(0x00165620, 0x101)
b32 CAni::LoadFile(CSoundMgr* soundRegistry, const char* filename, i32 unused) {
    CFile file;
    if (!file.Open(filename, CFile::modeRead, NULL)) {
        return false;
    }
    u32 fileSize = file.GetLength();
    u8* data = new u8[fileSize];
    if (file.Read(data, fileSize) == 0) {
        delete[] data;
        return false;
    }
    b32 loaded = Build(soundRegistry, data, 0);
    delete[] data;
    return loaded;
}

RVA(0x00165730, 0x4c)
void CAni::DeleteAll() {
    for (i32 i = 0; i < m_records.GetSize(); i++) {
        CAniFrameRecord* record = static_cast<CAniFrameRecord*>(m_records.GetAt(i));
        if (record != NULL) {
            delete record;
        }
    }
    if (m_name != NULL) {
        delete[] m_name;
        m_name = NULL;
    }
    m_records.RemoveAll();
}

RVA_COMPGEN(0x00165780, 0x1e, ??_GCAniFrameRecord@@UAEPAXI@Z)

RVA_COMPGEN(0x001657a0, 0x66, ??1CAniFrameRecord@@UAE@XZ)
