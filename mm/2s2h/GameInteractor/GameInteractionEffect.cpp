/*
GameInteractionEffects is used in conjunction with GameInteractor.

It's intended to be used in places that want to interact with the game
while having checks built-in for if said effect is able to be executed.

Effects that can last for a certain amount of time (timed effects)
have functions to both enable and disable said effect.
*/

#include "GameInteractionEffect.h"
#include "GameInteractor.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/ShipInit.hpp"
#include "2s2h/Rando/Rando.h"
#include "2s2h/CustomMessage/CustomMessage.h"

extern "C" {
#include "variables.h"
#include "functions.h"
}

// Defined in DeveloperTools/SaveEditor.cpp; sets the day and time of day with the full
// day/night transition handling (weather, sequences, clock actor, half-day actor respawn).
void UpdateGameDayTime(s32 day, u16 time);

#define HEART_CONTAINER_HEALTH 0x10
#define MIN_HEALTH_CAPACITY (3 * HEART_CONTAINER_HEALTH)
#define MAX_HEALTH_CAPACITY (20 * HEART_CONTAINER_HEALTH)

GameInteractionEffectQueryResult GameInteractionEffectBase::Apply() {
    GameInteractionEffectQueryResult result = CanBeApplied();
    if (result != GameInteractionEffectQueryResult::Possible) {
        return result;
    }

    _Apply();
    return result;
}

/// For most effects, CanBeRemoved is the same as CanBeApplied. When its not: please override `CanBeRemoved`.
GameInteractionEffectQueryResult RemovableGameInteractionEffect::CanBeRemoved() {
    return CanBeApplied();
}

GameInteractionEffectQueryResult RemovableGameInteractionEffect::Remove() {
    GameInteractionEffectQueryResult result = CanBeRemoved();
    if (result == GameInteractionEffectQueryResult::Possible) {
        _Remove();
    }
    return result;
}

namespace GameInteractionEffect {

// MARK: - FillMagic
GameInteractionEffectQueryResult FillMagic::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (!gSaveContext.save.saveInfo.playerData.isMagicAcquired ||
               gSaveContext.save.saveInfo.playerData.magic >= gSaveContext.magicCapacity) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void FillMagic::_Apply() {
    gSaveContext.save.saveInfo.playerData.magic = gSaveContext.magicCapacity;
}

// MARK: - EmptyMagic
GameInteractionEffectQueryResult EmptyMagic::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (CVarGetInteger("gCheats.InfiniteMagic", 0)) {
        return GameInteractionEffectQueryResult::NotPossible;
    } else if (!gSaveContext.save.saveInfo.playerData.isMagicAcquired ||
               gSaveContext.save.saveInfo.playerData.magic <= 0) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void EmptyMagic::_Apply() {
    gSaveContext.save.saveInfo.playerData.magic = 0;
}

// MARK: - ModifyRupees
GameInteractionEffectQueryResult ModifyRupees::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (CVarGetInteger("gCheats.InfiniteRupees", 0)) {
        return GameInteractionEffectQueryResult::NotPossible;
    } else if ((parameters[0] < 0 && gSaveContext.save.saveInfo.playerData.rupees <= 0) ||
               (parameters[0] > 0 && gSaveContext.save.saveInfo.playerData.rupees >= CUR_CAPACITY(UPG_WALLET))) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void ModifyRupees::_Apply() {
    Rupees_ChangeBy(parameters[0]);
}

// MARK: - RemoveItem
GameInteractionEffectQueryResult RemoveItem::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (Rando::StaticData::GetItemIdFromVanillaItemId(parameters[0]) == RI_UNKNOWN) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void RemoveItem::_Apply() {
    Rando::RemoveItem(Rando::StaticData::GetItemIdFromVanillaItemId(parameters[0]));
}

// MARK: - GiveItem
GameInteractionEffectQueryResult GiveItem::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (Rando::StaticData::GetItemIdFromVanillaItemId(parameters[0]) == RI_UNKNOWN) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void GiveItem::_Apply() {
    Rando::GiveItem(Rando::StaticData::GetItemIdFromVanillaItemId(parameters[0]));
}

// MARK: - ModifyHealth
GameInteractionEffectQueryResult ModifyHealth::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (CVarGetInteger("gCheats.InfiniteHealth", 0)) {
        return GameInteractionEffectQueryResult::NotPossible;
    } else if ((parameters[0] > 0 &&
                gSaveContext.save.saveInfo.playerData.health >= gSaveContext.save.saveInfo.playerData.healthCapacity) ||
               (parameters[0] < 0 &&
                (gSaveContext.save.saveInfo.playerData.health + (HEART_CONTAINER_HEALTH * parameters[0]) <= 0))) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void ModifyHealth::_Apply() {
    gSaveContext.save.saveInfo.playerData.health =
        CLAMP(gSaveContext.save.saveInfo.playerData.health + (HEART_CONTAINER_HEALTH * parameters[0]), 0,
              gSaveContext.save.saveInfo.playerData.healthCapacity);
}

// MARK: - SetPlayerHealth
GameInteractionEffectQueryResult SetPlayerHealth::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (CVarGetInteger("gCheats.InfiniteHealth", 0)) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void SetPlayerHealth::_Apply() {
    gSaveContext.save.saveInfo.playerData.health =
        CLAMP(parameters[0], 0, gSaveContext.save.saveInfo.playerData.healthCapacity);
}

// MARK: - ModifyHeartContainers
GameInteractionEffectQueryResult ModifyHeartContainers::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if ((parameters[0] > 0 &&
                (gSaveContext.save.saveInfo.playerData.healthCapacity + (parameters[0] * HEART_CONTAINER_HEALTH) >
                 MAX_HEALTH_CAPACITY)) ||
               (parameters[0] < 0 &&
                (gSaveContext.save.saveInfo.playerData.healthCapacity + (parameters[0] * HEART_CONTAINER_HEALTH) <
                 MIN_HEALTH_CAPACITY))) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void ModifyHeartContainers::_Apply() {
    Health_GiveHearts(parameters[0]);
    gSaveContext.save.saveInfo.playerData.health =
        CLAMP_MAX(gSaveContext.save.saveInfo.playerData.health, gSaveContext.save.saveInfo.playerData.healthCapacity);
}

// MARK: - FreezePlayer
GameInteractionEffectQueryResult FreezePlayer::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (player == NULL || player->actor.freezeTimer > 0) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void FreezePlayer::_Apply() {
    GET_PLAYER(gPlayState)->actor.freezeTimer = 30;
}

// MARK: - PlayerInvincibility
static HOOK_ID sPlayerInvincibilityHookId = 0;

GameInteractionEffectQueryResult PlayerInvincibility::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void PlayerInvincibility::_Apply() {
    if (sPlayerInvincibilityHookId == 0) {
        sPlayerInvincibilityHookId =
            GameInteractor::Instance->RegisterGameHook<GameInteractor::OnGameStateUpdate>([]() {
                if (gPlayState != NULL) {
                    GET_PLAYER(gPlayState)->invincibilityTimer = 1;
                }
            });
    }
}

void PlayerInvincibility::_Remove() {
    if (sPlayerInvincibilityHookId != 0) {
        GameInteractor::Instance->UnregisterGameHook<GameInteractor::OnGameStateUpdate>(sPlayerInvincibilityHookId);
        sPlayerInvincibilityHookId = 0;
    }
}

// MARK: - KnockbackPlayer
GameInteractionEffectQueryResult KnockbackPlayer::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void KnockbackPlayer::_Apply() {
    Player* player = GET_PLAYER(gPlayState);
    f32 strength = parameters[0];
    func_800B8D98(gPlayState, &player->actor, strength * 5, player->actor.world.rot.y + 0x8000, strength * 5);
    static HOOK_ID sKnockbackBounceHookId = 0;
    GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::OnActorUpdate>(sKnockbackBounceHookId);
    sKnockbackBounceHookId =
        GameInteractor::Instance->RegisterGameHookForID<GameInteractor::OnActorUpdate>(ACTOR_PLAYER, [](Actor* actor) {
            Player* player = (Player*)actor;
            if (player->actor.bgCheckFlags & 0x08 && abs(player->speedXZ) > 15.0f) {
                player->yaw = ((player->actor.wallYaw - player->yaw) + player->actor.wallYaw) - 0x8000;
                Player_PlaySfx(player, NA_SE_PL_BODY_HIT);
            }

            if (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
                GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::OnActorUpdate>(
                    sKnockbackBounceHookId);
            }
        });
}

// MARK: - MoonCrash
GameInteractionEffectQueryResult MoonCrash::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void MoonCrash::_Apply() {
    Interface_StartMoonCrash(gPlayState);
}

// MARK: - TeleportPlayer
GameInteractionEffectQueryResult TeleportPlayer::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void TeleportPlayer::_Apply() {
    gPlayState->nextEntrance = parameters[0];
    gSaveContext.nextCutsceneIndex = 0;
    gPlayState->transitionTrigger = TRANS_TRIGGER_START;
    gPlayState->transitionType = TRANS_TYPE_INSTANT;
}

// MARK: - ShowTextbox
GameInteractionEffectQueryResult ShowTextbox::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (gPlayState->msgCtx.msgMode != MSGMODE_NONE) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (message.empty()) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void ShowTextbox::_Apply() {
    CustomMessage::StartTextbox(message);
}

// MARK: - SpeedModifier
GameInteractionEffectQueryResult SpeedModifier::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (mode < 0 || mode > 3) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void SpeedModifier::_Apply() {
    CVarSetInteger("gCheats.SpeedModifier.Mode", mode);
    CVarSetInteger("gCheats.SpeedModifier.Toggle", toggle);
    CVarSetFloat("gCheats.SpeedModifier.Value", CLAMP(value, 0.0f, 6.0f));

    ShipInit::Init("gCheats.SpeedModifier.Mode");
}

// MARK: - TimeSpeedModifier
GameInteractionEffectQueryResult TimeSpeedModifier::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void TimeSpeedModifier::_Apply() {
    if ((parameters[1] > 0) && (parameters[0] > parameters[1])) {
        gSaveContext.save.timeSpeedOffset = parameters[1];
    } else {
        gSaveContext.save.timeSpeedOffset = parameters[0];
    }
}

// MARK: - RestartCycle
GameInteractionEffectQueryResult RestartCycle::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if ((gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) ||
               (gPlayState->transitionMode != TRANS_MODE_OFF)) {
        // Mirrors func_8082DA90's guard before applying the Song of Time warp below.
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void RestartCycle::_Apply() {
    // Setting msgMode = MSGMODE_NEW_CYCLE_0 alone isn't enough: that state machine (z_message.c)
    // runs Sram_SaveEndOfCycle and gets as far as setting ocarinaMode = OCARINA_MODE_APPLY_SOT,
    // but nothing ever consumes that flag - the code that does (z_player.c's
    // OCARINA_MODE_APPLY_SOT handling, which sets nextEntrance/transitionTrigger to actually warp
    // into the "new cycle begins" cutscene) only runs from the player actor's ocarina-playing
    // action state, which is never entered this way. So we do both halves ourselves: the save
    // reset (mirroring MSGMODE_NEW_CYCLE_0's handler) and the warp (mirroring OCARINA_MODE_APPLY_SOT's).
    s16 savedDay = gSaveContext.save.day;
    u16 savedTime = gSaveContext.save.time;
    s16 savedCutsceneIndex = gSaveContext.save.cutsceneIndex;

    Sram_SaveEndOfCycle(gPlayState);
    gSaveContext.timerStates[TIMER_ID_MOON_CRASH] = TIMER_STATE_OFF;

    // Sram_SaveEndOfCycle doesn't touch these - in vanilla, reverting to human form/no mask is
    // done by the CS_MISC_PLAYER_FORM_HUMAN command in the "dawn of a new day" cutscene's own
    // script (z_demo.c), not by the save-reset step. Relying on that here would mean a player who
    // was mid-transformation (e.g. Fierce Deity) when RestartCycle fires stays that way unless our
    // synthetic warp happens to trigger that exact cutscene command, which isn't guaranteed the
    // same way it is for the real Song of Time flow. Reset them directly instead.
    gSaveContext.save.playerForm = PLAYER_FORM_HUMAN;
    gSaveContext.save.equippedMask = PLAYER_MASK_NONE;

    // Write the "start of cycle" backup snapshot with the CORRECT day=1/dawn state, before
    // restoring the live save below. If a moon crash ever happens without another RestartCycle in
    // between, Sram_ResetSaveFromMoonCrash reloads this exact flash slot verbatim (a raw memcpy,
    // no DayTelop/cutscene correction applied on reload) - so whatever day value is captured here
    // is exactly what the player lands on after the crash. Capturing it only AFTER restoring
    // savedDay/savedTime below would flash-write whatever stale day the *previous* cycle ended on
    // (e.g. day=4 from an earlier crash) instead of day=1, landing the post-crash reload on that
    // stale day instead of back at Day 1.
    gSaveContext.save.day = 1;
    gSaveContext.save.time = CLOCK_TIME(6, 0);

    if (gSaveContext.fileNum != 0xFF) {
        Sram_SetFlashPagesDefault(&gPlayState->sramCtx,
                                  gFlashSaveStartPages[gSaveContext.fileNum * FLASH_SAVE_MAIN_MULTIPLIER],
                                  gFlashSpecialSaveNumPages[gSaveContext.fileNum * FLASH_SAVE_MAIN_MULTIPLIER]);
        Sram_StartWriteToFlashDefault(&gPlayState->sramCtx);
    }

    // Now restore the pre-reset day/time/cutsceneIndex for the LIVE save, same as vanilla's
    // MSGMODE_NEW_CYCLE_0 handler (z_message.c:6210-6222) does. Sram_SaveEndOfCycle sets time to
    // CLOCK_TIME(6,0) - 1, i.e. one unit before dawn; leaving that (or the day=1/dawn value just
    // flashed above) live for even one more frame in the *currently running* scene would let the
    // existing EnTest4 actor's day/night transition detector (z_en_test4.c:465-480) see the very
    // next natural tick cross the dawn threshold and treat it as a legitimate transition,
    // incrementing `day` before the cutscene warp below even takes effect.
    //
    // We deliberately do NOT try to force day=1/dawn-time on the LIVE save ourselves afterward (an
    // earlier version of this code did, via a deferred OnSceneInit hook) - the 0xFFF7 cutscene we
    // warp into below contains CS_MISC_DAWN_OF_A_NEW_DAY (z_demo.c), which hands off to vanilla's
    // DayTelop_Update (z_daytelop.c). That code unconditionally sets day=1 and time=CLOCK_TIME(6,0)
    // once its ~2-3 second countdown finishes - day=0 is only ever a momentary value inside
    // Sram_SaveEndOfCycle itself, never a stable, observable state in normal play (day=0/4 are
    // called out elsewhere in this codebase as save-editor-only anomalies). Trying to force day=1
    // on the live save ourselves just fights a battle DayTelop_Update always wins moments later,
    // and doing so around a live scene transition is exactly what caused the second version of this
    // bug. Restoring the pre-reset values here and letting the same vanilla cutscene machinery real
    // Song of Time uses settle on day=1 is simpler and matches vanilla exactly.
    gSaveContext.save.day = savedDay;
    gSaveContext.save.time = savedTime;
    gSaveContext.save.cutsceneIndex = savedCutsceneIndex;

    if (gSaveContext.save.saveInfo.playerData.threeDayResetCount == 1) {
        gPlayState->nextEntrance = ENTRANCE(CUTSCENE, 1);
    } else {
        gPlayState->nextEntrance = ENTRANCE(CUTSCENE, 0);
    }
    gSaveContext.nextCutsceneIndex = 0xFFF7;
    gPlayState->transitionTrigger = TRANS_TRIGGER_START;
}

// MARK: - SetTime
GameInteractionEffectQueryResult SetTime::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void SetTime::_Apply() {
    // parameters[0] = day (e.g. 1 = first day), parameters[1] = time of day (CLOCK_TIME units)
    UpdateGameDayTime(parameters[0], (u16)parameters[1]);
}

// MARK: - SetCVar
GameInteractionEffectQueryResult SetCVar::CanBeApplied() {
    // Unlike gameplay effects, toggling a CVar doesn't need an active PlayState. Only guard against
    // an empty name, which would otherwise write a nameless variable.
    if (cvar.empty()) {
        return GameInteractionEffectQueryResult::NotPossible;
    }

    return GameInteractionEffectQueryResult::Possible;
}

void SetCVar::_Apply() {
    CVarSetInteger(cvar.c_str(), value);
    CVarSave();
    // Re-run any ShipInit funcs keyed to this CVar so enhancements register/unregister immediately,
    // matching the behavior of flipping the option in the menu.
    ShipInit::Init(cvar);
}
} // namespace GameInteractionEffect
