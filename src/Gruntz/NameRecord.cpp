#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GameInfo.h>

#include <string.h>

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118040, 0xb6)
i32 CGameInfo::SetNames(char* name, char* location, i32 unused) {
    if (name == NULL) {
        return 0;
    }
    i32 nameLength = strlen(name);
    if (nameLength < 0) {
        goto fail;
    }
    if (nameLength > 16) {
        return 0;
    }
    if (location != NULL) {
        i32 locationLength = strlen(name);
        if (locationLength < 0) {
            goto fail;
        }
        if (locationLength > 64) {
            goto fail;
        }
    }
    memset(&m_body, 0, sizeof(m_body));
    strcpy(m_body.m_name, name);
    if (location != NULL) {
        strcpy(m_body.m_location, location);
    }
    m_body.m_version = 1;
    return 1;
fail:
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118130, 0x44)
i32 CGameInfo::CopyBody(char* body) {
    if (body != NULL) {
        i32 nameLength = strlen(body + offsetof(CGameInfoBody, m_name));
        if (nameLength > 0 && nameLength < 16) {
            memcpy(&m_body, body, sizeof(m_body));
            HasSupportedVersion();
            return 1;
        }
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001181a0, 0x14)
void CGameInfo::ClearTime() {
    memset(&m_body.m_time, 0, sizeof(m_body.m_time));
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001181d0, 0x70)
i32 CGameInfo::UpdateBestScore(i32 score, i32 timeMs, i32 gameType) {
    if (score == 0) {
        return 0;
    }
    if (timeMs == 0) {
        return 0;
    }
    CGameInfoTime* best = &m_body.m_time;
    if (best == NULL) {
        return 0;
    }
    if (best->m_score > score) {
        return 0;
    }
    if (best->m_score == score && best->m_timeMs < timeMs) {
        return 0;
    }
    best->m_score = score;
    best->m_timeMs = timeMs;
    BuildGameDate(best);
    m_body.m_type = gameType;
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118260, 0x63)
i32 CGameInfo::CopyIfLarger(CGameInfoTime* src, i32 type) {
    if (src == NULL) {
        return 0;
    }
    CGameInfoTime* best = &m_body.m_time;
    if (best == NULL) {
        return 0;
    }
    if (best->m_score > src->m_score) {
        return 0;
    }
    if (best->m_score == src->m_score && best->m_timeMs < src->m_timeMs) {
        return 0;
    }
    *best = *src;
    m_body.m_type = type;
    return 1;
}
