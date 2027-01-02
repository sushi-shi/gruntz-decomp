#ifndef GRUNTZ_GAMEINFO_H
#define GRUNTZ_GAMEINFO_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

struct CUserScore {
    i32 m_unusedHeader;
    u32 m_score;
    u32 m_timeMs;

    i32 m_month;
    i32 m_day;
    i32 m_year;
    i32 m_unusedTail;
};

struct CUserBody {
    i32 m_flags;
    u32 m_version;
    i32 m_unused[2];
    char m_name[0x22];
    char m_location[0x82];
    CUserScore m_bestScore;
    u32 m_type;
};

class CUser : public CObject {
public:
    b32 Init(const char* name, const char* location, unsigned long unused);
    b32 CopyBody(char* body);
    void Reset();
    i32 UpdateBestScore(i32 score, i32 timeMs, i32 gameType);
    i32 CopyIfLarger(CUserScore* src, i32 type);
    i32 Validate();
    b32 FormatGameInfoString();

    CUserBody m_body;
};

i32 ValidateGameTime(CUserScore* t);
b32 BuildGameDate(CUserScore* out);

#endif // GRUNTZ_GAMEINFO_H
