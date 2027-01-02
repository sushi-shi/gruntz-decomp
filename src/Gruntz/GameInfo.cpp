#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GameInfo.h>

#include <Enums.h>
#include <Gruntz/Utils.h>

#include <stdio.h>
#include <string.h>
#include <time.h>

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118040, 0xb6)
b32 CUser::Init(const char* name, const char* location, unsigned long unused) {
    if (name == NULL) {
        return false;
    }
    i32 nameLength = strlen(name);
    if (nameLength < 0) {
        goto fail;
    }
    if (nameLength > 16) {
        return false;
    }
    if (location != NULL) {
        // Retail bug: this measures the name a second time. The length of the location is never
        // tested.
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
    return true;
fail:
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118130, 0x44)
b32 CUser::CopyBody(char* body) {
    if (body != NULL) {
        i32 nameLength = strlen(body + offsetof(CUserBody, m_name));
        if (nameLength > 0 && nameLength < 16) {
            memcpy(&m_body, body, sizeof(m_body));
            Validate();
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001181a0, 0x14)
void CUser::Reset() {
    memset(&m_body.m_bestScore, 0, sizeof(m_body.m_bestScore));
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001181d0, 0x70)
b32 CUser::UpdateBestScore(i32 score, i32 timeMs, i32 gameType) {
    if (score == 0) {
        return false;
    }
    if (timeMs == 0) {
        return false;
    }
    CUserScore* best = &m_body.m_bestScore;
    if (best == NULL) {
        return false;
    }
    if (best->m_score > score) {
        return false;
    }
    if (best->m_score == score && best->m_timeMs < timeMs) {
        return false;
    }
    best->m_score = score;
    best->m_timeMs = timeMs;
    BuildGameDate(best);
    m_body.m_type = gameType;
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00118260, 0x63)
b32 CUser::CopyIfLarger(CUserScore* src, i32 type) {
    if (src == NULL) {
        return false;
    }
    CUserScore* best = &m_body.m_bestScore;
    if (best == NULL) {
        return false;
    }
    if (best->m_score > src->m_score) {
        return false;
    }
    if (best->m_score == src->m_score && best->m_timeMs < src->m_timeMs) {
        return false;
    }
    *best = *src;
    m_body.m_type = type;
    return true;
}

DATA(0x0024ebf8)
char g_infoScratch[0x100] = {0};
DATA(0x0024ecf8)
char g_infoMaster[0x2000] = {0};

RVA(0x001182f0, 0xc)
b32 CUser::Validate() {
    return m_body.m_version == 1;
}

RVA(0x00118310, 0xc)
b32 ValidateGameTime(CUserScore* t) {
    return t != NULL;
}

RVA(0x00118330, 0x57)
b32 BuildGameDate(CUserScore* out) {
    if (out == NULL) {
        return false;
    }
    CTime now = CTime::GetCurrentTime();
    i32 mon = now.GetMonth();
    out->m_month = mon;
    i32 day = now.GetDay();
    out->m_day = day;
    i32 year = now.GetYear();
    out->m_year = year;
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001183b0, 0x211)
b32 CUser::FormatGameInfoString() {
    char* name = m_body.m_name;
    if (name == NULL) {
        return false;
    }
    if (strlen(name) == 0) {
        return false;
    }
    if (!Validate()) {
        return false;
    }

    g_infoMaster[0] = 0;
    sprintf(
        g_infoScratch,
        "Name=%s&Type=%i&Location=%s&Version=%lu",
        name,
        m_body.m_type,
        m_body.m_location,
        m_body.m_version
    );
    strcat(g_infoMaster, g_infoScratch);

    CUserScore* t = &m_body.m_bestScore;
    if (t == NULL) {
        return false;
    }
    if (!ValidateGameTime(t)) {
        memset(t, 0, sizeof(*t));
    }

    int a = 0, b = 0, c = 0;
    DissectTime(t->m_timeMs, &a, &b, &c);
    sprintf(g_infoScratch, "&S=%lu&H=%i&M=%02i&SE=%02i", t->m_score, a, b, c);
    strcat(g_infoMaster, g_infoScratch);

    sprintf(g_infoScratch, "&Month=%i&Day=%i&Year=%i", t->m_month, t->m_day, t->m_year);
    strcat(g_infoMaster, g_infoScratch);

    i32 chk = (69 * (b * a) + 1) * c + b + a + t->m_month + t->m_year + t->m_day + t->m_score;
    sprintf(g_infoScratch, "&Checksum=%lu", chk);
    strcat(g_infoMaster, g_infoScratch);

    if (g_infoMaster[0] != 0) {
        for (char* p = g_infoMaster; *p != 0; p++) {
            if (*p == ' ') {
                *p = '+';
            }
        }
    }
    return false;
}
