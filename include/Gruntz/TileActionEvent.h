#ifndef GRUNTZ_TILEACTIONEVENT_H
#define GRUNTZ_TILEACTIONEVENT_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/SerialArchive.h>

class CTileTriggerContainer;
class CGrunt;

class CBrickStack {
public:
    CBrickStack();

    ~CBrickStack() {
        m_initialized = false;
    }

    b32 Build(
        CTileTriggerContainer* owner,
        BrickTileId brickTile,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        const RECT& revealedToPlayer
    ) {
        if (m_initialized != false) {
            return false;
        }
        m_brickTile = brickTile;
        m_tileX = tileX;
        m_tileY = tileY;
        m_cellKey = cellKey;
        m_owner = owner;
        m_initialized = true;
        m_revealedToPlayer[0] = revealedToPlayer.left;
        m_revealedToPlayer[1] = revealedToPlayer.top;
        m_revealedToPlayer[2] = revealedToPlayer.right;
        m_revealedToPlayer[3] = revealedToPlayer.bottom;
        SetBrickTile(brickTile);
        return true;
    }

    b32 IsRevealedToPlayer(i32 playerIndex) const {
        return m_revealedToPlayer[playerIndex];
    }

    BrickTileId GetBrickTile() const {
        return m_brickTile;
    }

    b32 IsClaimCandidate(i32 playerIndex) const {
        BrickTileId id = GetBrickTile();
        b32 revealed = IsRevealedToPlayer(playerIndex);
        b32 candidate = false;
        if (revealed == false) {
            candidate = true;
        }
        if (revealed != false) {
            if (id == BRICKTILE_RED_1 || id == BRICKTILE_RED_2_TOP || id == BRICKTILE_RED_3_TOP
                || id == BRICKTILE_BLACK_1 || id == BRICKTILE_BLACK_2_TOP
                || id == BRICKTILE_BLACK_3_TOP || id == BRICKTILE_BLUE_1
                || id == BRICKTILE_BLUE_2_TOP || id == BRICKTILE_BLUE_3_TOP
                || id == BRICKTILE_BROWN_1 || id == BRICKTILE_BROWN_2 || id == BRICKTILE_BROWN_3) {
                candidate = true;
            }
        }
        return candidate;
    }

    b32 SetBrickTile(BrickTileId brickTile);

    b32 BreakTopBrick(CGrunt* grunt);

    b32 AddTopBrick(PickupType brick, PlayerSlot playerSlot);

    b32 Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload);

    b32 DeserializeFields(CFileMemBase* ar);

    b32 SerializeFields(CFileMemBase* ar);

    BrickTileId m_brickTile;
    i32 m_tileX;
    i32 m_tileY;
    i32 m_cellKey;
    b32 m_initialized;

    CTileTriggerContainer* m_owner;
    b32 m_revealedToPlayer[PLAYER_SLOT_COUNT];
};

#endif // GRUNTZ_TILEACTIONEVENT_H
