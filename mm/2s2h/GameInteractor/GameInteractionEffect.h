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

// Sets gSaveContext.save.timeSpeedOffset (see the earlier comment on this field elsewhere in this
// file). parameters[0] is the offset to apply. parameters[1] is an optional ceiling: if > 0 and
// parameters[0] exceeds it, the offset is clamped to the ceiling instead. Meant for driving this
// from a live control loop (e.g. compressing all 3 days into an external countdown timer) without
// the effective speed running away to an absurd value as the remaining real time shrinks toward
// zero - callers that don't need a ceiling can just omit parameters[1] (or pass 0) for uncapped
// behavior, same as before this was added.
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

// Immediately triggers the vanilla Song of Time reset flow (the same MSGMODE_NEW_CYCLE_0 state
// machine entered by confirming "yes" on the ocarina prompt - Sram_SaveEndOfCycle + reverting to
// newCycleSave), always landing at dawn of Day 1, just without going through the ocarina UI.
class RestartCycle : public GameInteractionEffectBase {
    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};

// Sets an integer console variable and applies it live. `cvar` is the full CVar name (e.g.
// "gEnhancements.Cutscenes.SkipStoryCutscenes") and `value` is the integer to set (0 to disable,
// non-zero to enable a toggle). After writing, ShipInit::Init(cvar) is run so enhancements keyed to
// that CVar register/unregister immediately, matching what flipping the option in the menu does.
class SetCVar : public GameInteractionEffectBase {
  public:
    std::string cvar;
    int32_t value = 0;

    GameInteractionEffectQueryResult CanBeApplied() override;
    void _Apply() override;
};
} // namespace GameInteractionEffect

#endif /* __cplusplus */
#endif /* GameInteractionEffect_h */
