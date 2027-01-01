#ifndef GRUNTZ_BRICKZLOGIC_H
#define GRUNTZ_BRICKZLOGIC_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/SerialArchive.h>

class CTriggerMgr;
class CGrunt;

class CBrickzLogic {
public:
    CBrickzLogic();

    ~CBrickzLogic() {
        m_initialized = false;
    }

    b32 Build(
        CTriggerMgr* owner,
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
        SetTile(brickTile);
        return true;
    }

    b32 IsRevealedToPlayer(i32 playerIndex) const {
        return m_revealedToPlayer[playerIndex];
    }

    i32 GetCellKey() const {
        return m_cellKey;
    }
    void SetOwner(CTriggerMgr* owner) {
        m_owner = owner;
    }

    BrickTileId GetBrickTile() const {
        return m_brickTile;
    }

    b32 SetTile(i32 brickTile);

    b32 Destroy(CGrunt* grunt);

    b32 AddBrick(i32 brick, i32 playerSlot);

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    b32 Load(CArchiver* ar);

    b32 Save(CArchiver* ar);

    BrickTileId m_brickTile;
    i32 m_tileX;
    i32 m_tileY;
    i32 m_cellKey;
    b32 m_initialized;

    CTriggerMgr* m_owner;
    void RevealToPlayer(i32 playerIndex) {
        if (playerIndex == IDX(PLAYER_SLOT_ALL)) {
            for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
                m_revealedToPlayer[player] = true;
            }
        } else {
            m_revealedToPlayer[playerIndex] = true;
        }
    }

    b32 m_revealedToPlayer[PLAYER_SLOT_COUNT];
};

#endif // GRUNTZ_BRICKZLOGIC_H
