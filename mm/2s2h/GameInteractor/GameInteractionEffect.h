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
    virtual void _Remove() {};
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

class RemoveItem : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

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

class TeleportPlayer : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class ShowTextbox : public GameInteractionEffectBase {
  public:
    std::string message;

    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class SpeedModifier : public GameInteractionEffectBase {
  public:
    int32_t mode = 0;
    int32_t toggle = 0;
    float value = 1.0f;

    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

class TimeSpeedModifier : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Sets the current day and time of day. parameters[0] = day (e.g. 1 for the first day),
// parameters[1] = time of day as a u16 CLOCK_TIME value (0x0000-0xFFFF).
class SetTime : public GameInteractionEffectBase, public ParameterizedGameInteractionEffect {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};
} // namespace GameInteractionEffect

#endif /* __cplusplus */
#endif /* GameInteractionEffect_h */
