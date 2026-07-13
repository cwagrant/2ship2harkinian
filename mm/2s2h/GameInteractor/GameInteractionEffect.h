#ifndef GameInteractionEffect_h
#define GameInteractionEffect_h

#include <stdint.h>

#ifdef __cplusplus
#include <string>
enum GameInteractionEffectQueryResult { Possible = 0x00, TemporarilyNotPossible = 0x01, NotPossible = 0xFF };

class GameInteractionEffectBase {
  public:
    virtual ~GameInteractionEffectBase() = default;
    virtual GameInteractionEffectQueryResult CanBeApplied() = 0;
    GameInteractionEffectQueryResult Apply();

  protected:
    virtual void _Apply() = 0;
};

class RemovableGameInteractionEffect : public GameInteractionEffectBase {
  public:
    virtual GameInteractionEffectQueryResult CanBeRemoved();
    GameInteractionEffectQueryResult Remove();

  protected:
    virtual void _Remove(){};
};

class ParameterizedGameInteractionEffect {
  public:
    int32_t parameters[3];
};

namespace GameInteractionEffect {
class FillMagic : public GameInteractionEffectBase {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class EmptyMagic : public GameInteractionEffectBase {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class ModifyRupees : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Takes away an item/quest flag the player currently has. parameters[0] is the vanilla ItemId
// (e.g. ITEM_SONG_TIME), not a RandoItemId; it's converted internally via
// Rando::StaticData::GetItemIdFromVanillaItemId.
class RemoveItem : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Grants an item/quest flag to the player. parameters[0] is the vanilla ItemId
// (e.g. ITEM_SONG_TIME), not a RandoItemId; it's converted internally via
// Rando::StaticData::GetItemIdFromVanillaItemId.
class GiveItem : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class ModifyHealth : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class SetPlayerHealth : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class ModifyHeartContainers : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class FreezePlayer : public GameInteractionEffectBase {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class PlayerInvincibility : public RemovableGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
    void _Remove() override;
};

class KnockbackPlayer : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class MoonCrash : public GameInteractionEffectBase {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Warps the player to an entrance table index. parameters[0] is the raw entranceId (the same
// value used for gPlayState->nextEntrance elsewhere, e.g. cutscene warps), not a packed
// scene/room/spawn triple like DeveloperTools/WarpPoint uses.
class TeleportPlayer : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Opens an NPC-style dialogue textbox with arbitrary text, bypassing the vanilla message table
// via the CustomMessage system.
class ShowTextbox : public GameInteractionEffectBase {
  public:
    std::string message;

    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class SpeedModifier : public GameInteractionEffectBase {
  public:
    // Mirrors gCheats.SpeedModifier.{Mode,Toggle,Value}: Mode 0=Off, 1=On, 2=Hold Button, 3=Toggle Button
    int32_t mode = 0;
    int32_t toggle = 0;
    float value = 1.0f;

    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};
} // namespace GameInteractionEffect

#endif /* __cplusplus */
#endif /* GameInteractionEffect_h */
