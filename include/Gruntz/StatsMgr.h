#ifndef GRUNTZ_STATSMGR_H
#define GRUNTZ_STATSMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Stats.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(PickupStatCounts)
    STATS_TOOL_COUNT = IDX(PICKUP_EQUIPPABLE_LAST) - IDX(PICKUP_EQUIPPABLE_FIRST) + 1,
    STATS_TOY_COUNT = IDX(PICKUP_TOYZ_LAST) - IDX(PICKUP_TOYZ_FIRST) + 1,
    STATS_TIMED_POWERUP_COUNT = IDX(PICKUP_TIMEDPOWERUP_LAST) - IDX(PICKUP_TIMEDPOWERUP_FIRST) + 1,
    STATS_CURSE_COUNT = IDX(PICKUP_CURSEZ_LAST) - IDX(PICKUP_CURSEZ_FIRST) + 1
GZ_ENUM_CONST_END(PickupStatCounts)

class CStatsMgr {
public:
    CStatsMgr();

    b32 Init(STATS* levelRecords);
    ~CStatsMgr() {
        Term();
    }
    void Term();
    void Reset();
    i32 GetLevelNumber() const {
        return m_levelNumber;
    }
    void SetLevel(i32 levelNumber);
    b32 IsCurrentAreaComplete() const {
        return m_currentAreaComplete;
    }
    b32 IsCustomLevel() const {
        return m_isCustomLevel;
    }
    void SetCustomLevel(b32 customLevel) {
        m_isCustomLevel = customLevel;
    }
    b32 IsWarpLetterFound() const {
        return m_warpLetterFound;
    }
    i32 GetElapsedTimeMs() const {
        return m_elapsedTimeMs;
    }

    void AddAvailableSecret() {
        ++m_secretsAvailable;
    }
    void AddAvailableTool() {
        ++m_toolzAvailable;
    }
    void AddAvailableToy() {
        ++m_toyzAvailable;
    }
    void AddAvailablePowerup() {
        ++m_powerupzAvailable;
    }
    void AddAvailableCoin() {
        ++m_coinsAvailable;
    }
    void RecordToolFound() {
        ++m_toolzCollected;
    }
    void RecordToyFound() {
        ++m_toyzCollected;
    }
    void RecordPowerupFound() {
        ++m_powerupzCollected;
    }
    void AddElapsedTime(i32 elapsedMs) {
        m_elapsedTimeMs += elapsedMs;
    }
    void RecordSecretFound() {
        ++m_secretsFound;
    }
    void RecordToolPickup(i32 playerIndex, PickupType type) {
        m_toolPickupsByPlayer[playerIndex][IDX(type) - IDX(PICKUP_EQUIPPABLE_FIRST)]++;
    }
    void RecordToyPickup(i32 playerIndex, PickupType type) {
        m_toyPickupsByPlayer[playerIndex][IDX(type) - IDX(PICKUP_TOYZ_FIRST)]++;
    }
    void RecordTimedPowerupPickup(i32 playerIndex, PickupType type) {
        m_timedPowerupPickupsByPlayer[playerIndex][IDX(type) - IDX(PICKUP_TIMEDPOWERUP_FIRST)]++;
    }
    void RecordCursePickup(i32 playerIndex, PickupType type) {
        m_cursePickupsByPlayer[playerIndex][IDX(type) - IDX(PICKUP_CURSEZ_FIRST)]++;
    }
    void RecordFlagCapture(i32 capturingPlayerIndex, i32 flagOwnerPlayerIndex);
    void ClearFlagCaptures();

    i32 GetToolPickupCount(i32 playerIndex) const {
        i32 sum = 0;
        for (i32 i = 0; i < STATS_TOOL_COUNT; i++) {
            sum += m_toolPickupsByPlayer[playerIndex][i];
        }
        return sum;
    }

    i32 GetToyPickupCount(i32 playerIndex) const {
        i32 sum = 0;
        for (i32 i = 0; i < STATS_TOY_COUNT; i++) {
            sum += m_toyPickupsByPlayer[playerIndex][i];
        }
        return sum;
    }

    i32 GetTimedPowerupPickupCount(i32 playerIndex) const {
        i32 sum = 0;
        for (i32 i = 0; i < STATS_TIMED_POWERUP_COUNT; i++) {
            sum += m_timedPowerupPickupsByPlayer[playerIndex][i];
        }
        return sum;
    }

    i32 GetCursePickupCount(i32 playerIndex) const {
        i32 sum = 0;
        for (i32 i = 0; i < STATS_CURSE_COUNT; i++) {
            sum += m_cursePickupsByPlayer[playerIndex][i];
        }
        return sum;
    }

    PickupType GetMostCollectedTool(i32 playerIndex) const {
        i32 best = -1;
        i32 bestIndex = 0;
        for (i32 i = 0; i < STATS_TOOL_COUNT; i++) {
            if (m_toolPickupsByPlayer[playerIndex][i] > best) {
                best = m_toolPickupsByPlayer[playerIndex][i];
                bestIndex = i;
            }
        }
        return static_cast<PickupType>(bestIndex + IDX(PICKUP_EQUIPPABLE_FIRST));
    }

    PickupType GetMostCollectedToy(i32 playerIndex) const {
        i32 best = -1;
        i32 bestIndex = 0;
        for (i32 i = 0; i < STATS_TOY_COUNT; i++) {
            if (m_toyPickupsByPlayer[playerIndex][i] > best) {
                best = m_toyPickupsByPlayer[playerIndex][i];
                bestIndex = i;
            }
        }
        return static_cast<PickupType>(bestIndex + IDX(PICKUP_TOYZ_FIRST));
    }

    PickupType GetMostCollectedTimedPowerup(i32 playerIndex) const {
        i32 best = -1;
        i32 bestIndex = 0;
        for (i32 i = 0; i < STATS_TIMED_POWERUP_COUNT; i++) {
            if (m_timedPowerupPickupsByPlayer[playerIndex][i] > best) {
                best = m_timedPowerupPickupsByPlayer[playerIndex][i];
                bestIndex = i;
            }
        }
        return static_cast<PickupType>(bestIndex + IDX(PICKUP_TIMEDPOWERUP_FIRST));
    }

    PickupType GetMostCollectedCurse(i32 playerIndex) const {
        i32 best = -1;
        i32 bestIndex = 0;
        for (i32 i = 0; i < STATS_CURSE_COUNT; i++) {
            if (m_cursePickupsByPlayer[playerIndex][i] > best) {
                best = m_cursePickupsByPlayer[playerIndex][i];
                bestIndex = i;
            }
        }
        return static_cast<PickupType>(bestIndex + IDX(PICKUP_CURSEZ_FIRST));
    }

    i32 CountAllFlagCaptures(i32 playerIndex);
    i32 GetFlagCapture(i32 capturingPlayerIndex, i32 flagOwnerPlayerIndex);
    void IncreaseSpawnedGruntz(i32 playerIndex) {
        m_gruntzSpawnedByPlayer[playerIndex]++;
    }
    void IncreaseKillz(i32 killerPlayerIndex, i32 victimPlayerIndex);
    void ResetKillz();
    i32 GetKillz(i32 playerIndex);
    b32 IsLevelPerfect(i32 unused);
    b32 IsGamePerfect();
    float GetAreaCoinPercentage();
    b32 GotAllWarpLetters();
    i32 GetToyzArea();
    i32 GetPossibleToyzArea();
    i32 GetToolzArea();
    i32 GetPossibleToolzArea();
    i32 GetPowerupzArea();
    i32 GetPossiblePowerupzArea();
    i32 GetSecretzArea();
    i32 GetPossibleSecretzArea();
    i32 GetCoinzArea();
    i32 GetPossibleCoinzArea();
    i32 GetDeathzArea();
    i32 SumGruntzExitedForCurrentArea();
    i32 GetCompletionTimeArea();
    b32 GotWarpLetter(i32 letterIndex);
    void UpdateLevelStats(i32 levelNumber, b32 writeAvailableCounts);
    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    STATS* m_levelRecords;
    i32 m_levelNumber;
    b32 m_isCustomLevel;
    b32 m_currentAreaComplete;

    i32 m_elapsedTimeMs;
    i32 m_toyzCollected;
    i32 m_toolzCollected;
    i32 m_gruntzExited;
    i32 m_gruntzLost;
    i32 m_powerupzCollected;
    i32 m_secretsFound;
    i32 m_coinsCollected;
    i32 m_toyzAvailable;
    i32 m_toolzAvailable;
    i32 m_powerupzAvailable;
    i32 m_secretsAvailable;
    i32 m_coinsAvailable;
    b32 m_warpLetterFound;
    i32 m_gruntzSpawnedByPlayer[PLAYER_SLOT_COUNT];
    i32 m_killsByPlayer[PLAYER_SLOT_COUNT][PLAYER_SLOT_COUNT];
    i32 m_flagCapturesByPlayer[PLAYER_SLOT_COUNT][PLAYER_SLOT_COUNT];

    i32 m_toolPickupsByPlayer[PLAYER_SLOT_COUNT][STATS_TOOL_COUNT];
    i32 m_toyPickupsByPlayer[PLAYER_SLOT_COUNT][STATS_TOY_COUNT];
    i32 m_timedPowerupPickupsByPlayer[PLAYER_SLOT_COUNT][STATS_TIMED_POWERUP_COUNT];
    i32 m_cursePickupsByPlayer[PLAYER_SLOT_COUNT][STATS_CURSE_COUNT];
};

inline CStatsMgr::CStatsMgr() {
    Reset();
}

#endif // GRUNTZ_STATSMGR_H
