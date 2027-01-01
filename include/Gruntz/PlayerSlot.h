#ifndef GRUNTZ_PLAYERSLOT_H
#define GRUNTZ_PLAYERSLOT_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CompConAI.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PlayerSlotId.h>
#include <Gruntz/SerialArchive.h>

struct PlayerLatency {
    PlayerLatency() {
        m_averageRoundTripMs = 0;
        m_sampleCount = 0;
    }
    RVA(0x000832e0, 0x1)
    ~PlayerLatency() {}

    void Clear() {
        m_averageRoundTripMs = 0;
        m_sampleCount = 0;
    }

    void AddSample(i32 roundTripMs) {
        m_averageRoundTripMs =
            (m_averageRoundTripMs * m_sampleCount + roundTripMs) / (m_sampleCount + 1);
        m_sampleCount++;
    }

    i32 m_averageRoundTripMs;
    i32 m_sampleCount;
};

class CPlayerSlot {
    inline void Clear();

public:
    CPlayerSlot();
    RVA(0x00083260, 0x57)
    ~CPlayerSlot() {
        Term();
    }

    b32 Init(i32 index);
    void Term();
    b32 Reset();

    b32 ChangeColor(i32 color);

protected:
    b32 ActivatePlayer();

public:
    RVA(0x0001f450, 0x20)
    CString GetName() {
        return m_name;
    }
    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    b32 Deactivate();
    CString GetDefaultPlayerName(i32);

    static b32 FillColorListBox(HWND hDlg, u32 nID, i32 curSel);
    static b32 FillSkillListBox(HWND hDlg, u32 nID, i32 curSel);
    static CString GetColorString(i32 color, b32 upper);
    static CString GetSkillString(i32 difficulty, b32 upper);
    static void ResetColorAvail();
    static i32 FindFreeColor();
    static void SetColorAvail(i32 color, b32 available);
    static b32 IsColorAvail(i32 color);

    b32 IsHumanControlled() const {
        return m_humanControlled;
    }

    void SetHumanControlled(b32 controlled) {
        m_humanControlled = controlled;
    }

    i32 GetPlayerIndex() const {
        return m_playerIndex;
    }

    i32 GetNetworkPlayerId() const {
        return m_networkPlayerId;
    }

    i32 GetWarlordObjectId() const {
        return m_warlordObjectId;
    }

    void SetWarlordObjectId(i32 objectId) {
        m_warlordObjectId = objectId;
    }

    i32 GetFocusX() const {
        return m_focusX;
    }

    i32 GetFocusY() const {
        return m_focusY;
    }

    void SetFocus(i32 x, i32 y) {
        m_focusX = x;
        m_focusY = y;
    }

    ColorTint GetColor() const {
        return m_color;
    }

    b32 IsActive() const {
        return m_active;
    }

    b32 HasJoinedRound() const {
        return m_joined;
    }

    b32 HasDropped() const {
        return m_dropped;
    }

    b32 IsEliminated() const {
        return m_eliminated;
    }

    void SetEliminated(b32 eliminated) {
        m_eliminated = eliminated;
    }

    BattlezDifficulty GetDifficulty() const {
        return m_difficulty;
    }

    i32 GetMaxGruntz() const {
        return m_maxGruntz;
    }

    void SetColor(ColorTint color) {
        m_color = color;
    }
    void SetDifficulty(BattlezDifficulty difficulty) {
        m_difficulty = difficulty;
    }
    void SetMaxGruntz(i32 maxGruntz) {
        m_maxGruntz = maxGruntz;
    }
    void SetActive(b32 active) {
        m_active = active;
    }
    b32 IsReady() const {
        return m_ready;
    }
    void SetReady(b32 ready) {
        m_ready = ready;
    }
    void SetDropped(b32 dropped) {
        m_dropped = dropped;
    }
    void SetJoinedRound(b32 joined) {
        m_joined = joined;
    }
    void SetNetworkPlayerId(i32 networkPlayerId) {
        m_networkPlayerId = networkPlayerId;
    }
    b32 IsOptionsPresenceCounted() const {
        return m_optionsPresenceCounted;
    }
    void SetOptionsPresenceCounted(b32 optionsPresenceCounted) {
        m_optionsPresenceCounted = optionsPresenceCounted;
    }

    CCompConAI* GetCompConAI() {
        return &m_compConAI;
    }

    i32 m_playerIndex;
    CString m_name;
    ColorTint m_color;

    i32 m_warlordObjectId;
    BattlezDifficulty m_difficulty;
    b32 m_humanControlled;

    i32 m_networkPlayerId;
    b32 m_ready;
    b32 m_active;
    b32 m_eliminated;
    b32 m_joined;
    b32 m_dropped;

    b32 m_optionsPresenceCounted;

    CCompConAI m_compConAI;
    i32 m_focusX;
    i32 m_focusY;
    i32 m_maxGruntz;

    PlayerLatency m_latency;
};

#endif // GRUNTZ_PLAYERSLOT_H
