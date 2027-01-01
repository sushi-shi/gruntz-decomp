#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/StatsMgr.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SerialArchive.h>
#include <Io/FileMem.h>

#include <stddef.h>

static inline i32 AreaFirstIndex(i32 levelNumber) {
    return (levelNumber - 1) / QUESTLEVEL_PER_AREA * QUESTLEVEL_PER_AREA;
}

RVA(0x000fc9c0, 0x17)
b32 CStatsMgr::Init(STATS* levelRecords) {
    Reset();
    m_levelRecords = levelRecords;
    return true;
}

RVA(0x000fc9f0, 0x5)
void CStatsMgr::Term() {
    Reset();
}

RVA(0x000fca10, 0x8a)
void CStatsMgr::Reset() {
    m_levelNumber = 0;
    m_isCustomLevel = false;
    m_currentAreaComplete = false;
    m_elapsedTimeMs = 0;
    m_toyzCollected = 0;
    m_toolzCollected = 0;
    m_gruntzExited = 0;
    m_gruntzLost = 0;
    m_powerupzCollected = 0;
    m_secretsFound = 0;
    m_coinsCollected = 0;
    m_warpLetterFound = false;
    m_toolzAvailable = 0;
    m_toyzAvailable = 0;
    m_powerupzAvailable = 0;
    m_secretsAvailable = 0;
    m_coinsAvailable = 0;
    ResetKillz();
    ClearFlagCaptures();
    i32 i;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_gruntzSpawnedByPlayer[i] = 0;
    }
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 pickup = 0; pickup < STATS_TOOL_COUNT; ++pickup) {
            m_toolPickupsByPlayer[i][pickup] = 0;
        }
    }
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 pickup = 0; pickup < STATS_TOY_COUNT; ++pickup) {
            m_toyPickupsByPlayer[i][pickup] = 0;
        }
    }
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 pickup = 0; pickup < STATS_TIMED_POWERUP_COUNT; ++pickup) {
            m_timedPowerupPickupsByPlayer[i][pickup] = 0;
        }
    }
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 pickup = 0; pickup < STATS_CURSE_COUNT; ++pickup) {
            m_cursePickupsByPlayer[i][pickup] = 0;
        }
    }
}

RVA(0x000fcad0, 0x53)
void CStatsMgr::SetLevel(i32 levelNumber) {
    m_levelNumber = levelNumber;
    if (levelNumber > IDX(QUESTLEVEL_LAST)) {
        m_currentAreaComplete = false;
        return;
    }
    i32 areaFirstIndex = AreaFirstIndex(levelNumber);
    b32 areaComplete = true;
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        if (m_levelRecords[i].m_completed == false) {
            areaComplete = false;
        }
    }
    m_currentAreaComplete = areaComplete;
}

RVA(0x000fcb50, 0x2b)
void CStatsMgr::RecordFlagCapture(i32 capturingPlayerIndex, i32 flagOwnerPlayerIndex) {
    // Retail bug: both tests let the number 4 pass, and there are only four players.
    // CGruntMgr::Update calls this with it, and the flag lands outside the table. It should be <.
    if (capturingPlayerIndex >= 0 && capturingPlayerIndex <= PLAYER_SLOT_COUNT
        && flagOwnerPlayerIndex >= 0 && flagOwnerPlayerIndex <= PLAYER_SLOT_COUNT) {
        m_flagCapturesByPlayer[capturingPlayerIndex][flagOwnerPlayerIndex] = 1;
    }
}

RVA(0x000fcb90, 0x12)
void CStatsMgr::ClearFlagCaptures() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 j = 0; j < PLAYER_SLOT_COUNT; j++) {
            m_flagCapturesByPlayer[i][j] = 0;
        }
    }
}

RVA(0x000fcbc0, 0x3a)
i32 CStatsMgr::CountAllFlagCaptures(i32 playerIndex) {
    if (playerIndex < 0 || playerIndex > PLAYER_SLOT_COUNT) {
        return 0;
    }
    // Retail bug: this adds up the flags of all players and not only those of playerIndex. On the
    // page of statistics the flags stand beside their place as soon as two players have captured
    // one.
    i32 sum = 0;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 j = 0; j < PLAYER_SLOT_COUNT; j++) {
            sum += m_flagCapturesByPlayer[i][j];
        }
    }
    return sum;
}

RVA(0x000fcc10, 0x2f)
i32 CStatsMgr::GetFlagCapture(i32 capturingPlayerIndex, i32 flagOwnerPlayerIndex) {
    if (capturingPlayerIndex >= 0 && capturingPlayerIndex <= PLAYER_SLOT_COUNT
        && flagOwnerPlayerIndex >= 0 && flagOwnerPlayerIndex <= PLAYER_SLOT_COUNT) {
        return m_flagCapturesByPlayer[capturingPlayerIndex][flagOwnerPlayerIndex];
    }
    return 0;
}

RVA(0x000fcc50, 0x2a)
void CStatsMgr::IncreaseKillz(i32 killerPlayerIndex, i32 victimPlayerIndex) {
    if (killerPlayerIndex >= 0 && killerPlayerIndex <= PLAYER_SLOT_COUNT && victimPlayerIndex >= 0
        && victimPlayerIndex <= PLAYER_SLOT_COUNT && killerPlayerIndex != victimPlayerIndex) {
        m_killsByPlayer[killerPlayerIndex][victimPlayerIndex]++;
    }
}

RVA(0x000fcc90, 0xf)
void CStatsMgr::ResetKillz() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        for (i32 j = 0; j < PLAYER_SLOT_COUNT; j++) {
            m_killsByPlayer[i][j] = 0;
        }
    }
}

RVA(0x000fccb0, 0x21)
i32 CStatsMgr::GetKillz(i32 playerIndex) {
    i32 sum = 0;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        sum += m_killsByPlayer[playerIndex][i];
    }
    return sum;
}

RVA(0x000fccf0, 0x57)
b32 CStatsMgr::IsGamePerfect() {
    for (i32 i = 0; i < IDX(QUESTLEVEL_CAMPAIGN_LAST); i++) {
        STATS* levelStats = &m_levelRecords[i];
        if (levelStats->m_completed == false) {
            return false;
        }
        if (levelStats->m_warpLetterFound == false) {
            return false;
        }
        if (levelStats->m_toolzCollected < levelStats->m_toolzAvailable) {
            return false;
        }
        if (levelStats->m_toyzCollected < levelStats->m_toyzAvailable) {
            return false;
        }
        if (levelStats->m_powerupzCollected < levelStats->m_powerupzAvailable) {
            return false;
        }
        if (levelStats->m_secretsFound < levelStats->m_secretsAvailable) {
            return false;
        }
        if (levelStats->m_coinsCollected < levelStats->m_coinsAvailable) {
            return false;
        }
    }
    return true;
}

RVA(0x000fcd70, 0x61)
b32 CStatsMgr::IsLevelPerfect(i32 unused) {
    if (m_warpLetterFound == false) {
        return false;
    }
    if (m_toyzAvailable > m_toyzCollected) {
        return false;
    }
    if (m_toolzAvailable > m_toolzCollected) {
        return false;
    }
    if (m_powerupzAvailable > m_powerupzCollected) {
        return false;
    }
    if (m_secretsAvailable > m_secretsFound) {
        return false;
    }
    return m_coinsAvailable <= m_coinsCollected;
}

RVA(0x000fce00, 0x56)
float CStatsMgr::GetAreaCoinPercentage() {
    float availableCoins = 0.0f;
    float collectedCoins = 0.0f;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = 0; i < QUESTLEVEL_PER_AREA; i++) {
        availableCoins += m_levelRecords[areaFirstIndex + i].m_coinsAvailable;
        collectedCoins += m_levelRecords[areaFirstIndex + i].m_coinsCollected;
    }
    if (0.0f == availableCoins) {
        return 0.0f;
    }
    return collectedCoins / availableCoins;
}

RVA(0x000fce80, 0x32)
b32 CStatsMgr::GotAllWarpLetters() {
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = 0; i < QUESTLEVEL_PER_AREA; i++) {
        if (m_levelRecords[areaFirstIndex + i].m_warpLetterFound == false) {
            return false;
        }
    }
    return true;
}

RVA(0x000fced0, 0x31)
b32 CStatsMgr::GotWarpLetter(i32 letterIndex) {
    i32 levelIndex = letterIndex + AreaFirstIndex(m_levelNumber);
    if (levelIndex == m_levelNumber - 1) {
        return m_warpLetterFound;
    }
    STATS* levelStats = &m_levelRecords[levelIndex];
    return levelStats->m_warpLetterFound;
}

RVA(0x000fcf20, 0x37)
i32 CStatsMgr::GetToyzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_toyzCollected;
    }
    return sum;
}

RVA(0x000fcf70, 0x37)
i32 CStatsMgr::GetPossibleToyzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_toyzAvailable;
    }
    return sum;
}

RVA(0x000fcfc0, 0x37)
i32 CStatsMgr::GetToolzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_toolzCollected;
    }
    return sum;
}

RVA(0x000fd010, 0x37)
i32 CStatsMgr::GetPossibleToolzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_toolzAvailable;
    }
    return sum;
}

RVA(0x000fd060, 0x37)
i32 CStatsMgr::GetPowerupzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_powerupzCollected;
    }
    return sum;
}

RVA(0x000fd0b0, 0x37)
i32 CStatsMgr::GetPossiblePowerupzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_powerupzAvailable;
    }
    return sum;
}

RVA(0x000fd100, 0x37)
i32 CStatsMgr::GetSecretzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_secretsFound;
    }
    return sum;
}

RVA(0x000fd150, 0x37)
i32 CStatsMgr::GetPossibleSecretzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_secretsAvailable;
    }
    return sum;
}

RVA(0x000fd1a0, 0x37)
i32 CStatsMgr::GetCoinzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_coinsCollected;
    }
    return sum;
}

RVA(0x000fd1f0, 0x37)
i32 CStatsMgr::GetPossibleCoinzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_coinsAvailable;
    }
    return sum;
}

RVA(0x000fd240, 0x37)
i32 CStatsMgr::GetDeathzArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_gruntzLost;
    }
    return sum;
}

RVA(0x000fd290, 0x37)
i32 CStatsMgr::SumGruntzExitedForCurrentArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_gruntzExited;
    }
    return sum;
}

RVA(0x000fd2e0, 0x37)
i32 CStatsMgr::GetCompletionTimeArea() {
    i32 sum = 0;
    i32 areaFirstIndex = AreaFirstIndex(m_levelNumber);
    for (i32 i = areaFirstIndex; i < areaFirstIndex + QUESTLEVEL_PER_AREA; i++) {
        sum += m_levelRecords[i].m_elapsedTimeMs;
    }
    return sum;
}

RVA(0x000fd330, 0x84)
void CStatsMgr::UpdateLevelStats(i32 levelNumber, b32 writeAvailableCounts) {
    STATS* levelStats = &m_levelRecords[levelNumber - 1];
    if (writeAvailableCounts == false) {
        levelStats->m_completed = true;
        levelStats->m_elapsedTimeMs = m_elapsedTimeMs;
        levelStats->m_toyzCollected = m_toyzCollected;
        levelStats->m_toolzCollected = m_toolzCollected;
        levelStats->m_gruntzExited = m_gruntzExited;
        levelStats->m_gruntzLost = m_gruntzLost;
        levelStats->m_powerupzCollected = m_powerupzCollected;
        levelStats->m_secretsFound = m_secretsFound;
        levelStats->m_coinsCollected = m_coinsCollected;
        levelStats->m_warpLetterFound = m_warpLetterFound;
        levelStats->m_isEasyMode = g_gameReg->GetEasyMode();
    } else {
        levelStats->m_toyzAvailable = m_toyzAvailable;
        levelStats->m_toolzAvailable = m_toolzAvailable;
        levelStats->m_powerupzAvailable = m_powerupzAvailable;
        levelStats->m_secretsAvailable = m_secretsAvailable;
        levelStats->m_coinsAvailable = m_coinsAvailable;
    }
}

RVA(0x000fd3f0, 0x425)
b32 CStatsMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    i32 i;
    i32 j;
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_levelNumber, sizeof(m_levelNumber));
            ar->Write(&m_isCustomLevel, sizeof(m_isCustomLevel));
            ar->Write(&m_currentAreaComplete, sizeof(m_currentAreaComplete));
            ar->Write(&m_elapsedTimeMs, sizeof(m_elapsedTimeMs));
            ar->Write(&m_toyzCollected, sizeof(m_toyzCollected));
            ar->Write(&m_toolzCollected, sizeof(m_toolzCollected));
            ar->Write(&m_gruntzExited, sizeof(m_gruntzExited));
            ar->Write(&m_gruntzLost, sizeof(m_gruntzLost));
            ar->Write(&m_powerupzCollected, sizeof(m_powerupzCollected));
            ar->Write(&m_secretsFound, sizeof(m_secretsFound));
            ar->Write(&m_coinsCollected, sizeof(m_coinsCollected));
            ar->Write(&m_toyzAvailable, sizeof(m_toyzAvailable));
            ar->Write(&m_toolzAvailable, sizeof(m_toolzAvailable));
            ar->Write(&m_powerupzAvailable, sizeof(m_powerupzAvailable));
            ar->Write(&m_secretsAvailable, sizeof(m_secretsAvailable));
            ar->Write(&m_coinsAvailable, sizeof(m_coinsAvailable));
            ar->Write(&m_warpLetterFound, sizeof(m_warpLetterFound));
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                ar->Write(&m_gruntzSpawnedByPlayer[i], sizeof(m_gruntzSpawnedByPlayer[i]));
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < PLAYER_SLOT_COUNT; j++) {
                    ar->Write(&m_killsByPlayer[i][j], sizeof(m_killsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < PLAYER_SLOT_COUNT; j++) {
                    ar->Write(&m_flagCapturesByPlayer[i][j], sizeof(m_flagCapturesByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TOOL_COUNT; j++) {
                    ar->Write(&m_toolPickupsByPlayer[i][j], sizeof(m_toolPickupsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TOY_COUNT; j++) {
                    ar->Write(&m_toyPickupsByPlayer[i][j], sizeof(m_toyPickupsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TIMED_POWERUP_COUNT; j++) {
                    ar->Write(
                        &m_timedPowerupPickupsByPlayer[i][j],
                        sizeof(m_timedPowerupPickupsByPlayer[i][j])
                    );
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_CURSE_COUNT; j++) {
                    ar->Write(&m_cursePickupsByPlayer[i][j], sizeof(m_cursePickupsByPlayer[i][j]));
                }
            }
            break;
        case SERIAL_LOAD:
            ar->Read(&m_levelNumber, sizeof(m_levelNumber));
            ar->Read(&m_isCustomLevel, sizeof(m_isCustomLevel));
            ar->Read(&m_currentAreaComplete, sizeof(m_currentAreaComplete));
            ar->Read(&m_elapsedTimeMs, sizeof(m_elapsedTimeMs));
            ar->Read(&m_toyzCollected, sizeof(m_toyzCollected));
            ar->Read(&m_toolzCollected, sizeof(m_toolzCollected));
            ar->Read(&m_gruntzExited, sizeof(m_gruntzExited));
            ar->Read(&m_gruntzLost, sizeof(m_gruntzLost));
            ar->Read(&m_powerupzCollected, sizeof(m_powerupzCollected));
            ar->Read(&m_secretsFound, sizeof(m_secretsFound));
            ar->Read(&m_coinsCollected, sizeof(m_coinsCollected));
            ar->Read(&m_toyzAvailable, sizeof(m_toyzAvailable));
            ar->Read(&m_toolzAvailable, sizeof(m_toolzAvailable));
            ar->Read(&m_powerupzAvailable, sizeof(m_powerupzAvailable));
            ar->Read(&m_secretsAvailable, sizeof(m_secretsAvailable));
            ar->Read(&m_coinsAvailable, sizeof(m_coinsAvailable));
            ar->Read(&m_warpLetterFound, sizeof(m_warpLetterFound));
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                ar->Read(&m_gruntzSpawnedByPlayer[i], sizeof(m_gruntzSpawnedByPlayer[i]));
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < PLAYER_SLOT_COUNT; j++) {
                    ar->Read(&m_killsByPlayer[i][j], sizeof(m_killsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < PLAYER_SLOT_COUNT; j++) {
                    ar->Read(&m_flagCapturesByPlayer[i][j], sizeof(m_flagCapturesByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TOOL_COUNT; j++) {
                    ar->Read(&m_toolPickupsByPlayer[i][j], sizeof(m_toolPickupsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TOY_COUNT; j++) {
                    ar->Read(&m_toyPickupsByPlayer[i][j], sizeof(m_toyPickupsByPlayer[i][j]));
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_TIMED_POWERUP_COUNT; j++) {
                    ar->Read(
                        &m_timedPowerupPickupsByPlayer[i][j],
                        sizeof(m_timedPowerupPickupsByPlayer[i][j])
                    );
                }
            }
            for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
                for (j = 0; j < STATS_CURSE_COUNT; j++) {
                    ar->Read(&m_cursePickupsByPlayer[i][j], sizeof(m_cursePickupsByPlayer[i][j]));
                }
            }
            break;
    }
    return true;
}
