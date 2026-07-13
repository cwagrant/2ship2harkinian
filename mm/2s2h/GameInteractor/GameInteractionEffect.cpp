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

// A heart container is worth 0x10 health, MM allows between 3 and 20 heart containers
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
    gSaveContext.save.saveInfo.playerData.health = CLAMP(
        gSaveContext.save.saveInfo.playerData.health + (HEART_CONTAINER_HEALTH * parameters[0]), 0,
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
    } else if ((parameters[0] > 0 && (gSaveContext.save.saveInfo.playerData.healthCapacity +
                                       (parameters[0] * HEART_CONTAINER_HEALTH) > MAX_HEALTH_CAPACITY)) ||
               (parameters[0] < 0 && (gSaveContext.save.saveInfo.playerData.healthCapacity +
                                       (parameters[0] * HEART_CONTAINER_HEALTH) < MIN_HEALTH_CAPACITY))) {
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
        sPlayerInvincibilityHookId = GameInteractor::Instance->RegisterGameHook<GameInteractor::OnGameStateUpdate>([]() {
            if (gPlayState != NULL) {
                // Reasserted every frame so the timer never counts down to 0 and lets damage through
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

    // Same-frame TRAP_KNOCKBACK behavior (Traps.cpp): stop the player sliding into a wall
    // indefinitely by redirecting them along the wall once they land, until they hit the ground.
    static HOOK_ID sKnockbackBounceHookId = 0;
    GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::OnActorUpdate>(sKnockbackBounceHookId);
    sKnockbackBounceHookId = GameInteractor::Instance->RegisterGameHookForID<GameInteractor::OnActorUpdate>(
        ACTOR_PLAYER, [](Actor* actor) {
            Player* player = (Player*)actor;
            if (player->actor.bgCheckFlags & 0x08 && abs(player->speedXZ) > 15.0f) {
                player->yaw = ((player->actor.wallYaw - player->yaw) + player->actor.wallYaw) - 0x8000;
                Player_PlaySfx(player, NA_SE_PL_BODY_HIT);
            }

            if (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
                GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::OnActorUpdate>(sKnockbackBounceHookId);
            }
        });
}

// MARK: - MoonCrash
GameInteractionEffectQueryResult MoonCrash::CanBeApplied() {
    if (gPlayState == NULL) {
        return GameInteractionEffectQueryResult::TemporarilyNotPossible;
    } else if (gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        // Already mid-transition (e.g. entering a door, or the moon crash was just triggered);
        // Interface_StartMoonCrash would stomp on it.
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
        // Already mid-transition; stomping nextEntrance/transitionTrigger here would conflict
        // with whatever transition is already in progress.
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
        // Don't stomp on a textbox that's already open (vanilla dialogue, another ShowTextbox, etc).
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

    // CVars alone don't re-evaluate the COND_HOOK/COND_VB_SHOULD in RegisterLinkSpeedModifier;
    // that only happens when the CVar UI widgets change, so trigger it manually here too.
    ShipInit::Init("gCheats.SpeedModifier.Mode");
}
} // namespace GameInteractionEffect
