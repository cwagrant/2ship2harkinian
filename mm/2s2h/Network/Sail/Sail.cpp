#include "Sail.h"
#include <libultraship/libultraship.h>
#include <nlohmann/json.hpp>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/GameInteractor/GameInteractionEffect.h"

extern "C" {
#include "variables.h"
}

template <class DstType, class SrcType> bool IsType(const SrcType* src) {
    return dynamic_cast<const DstType*>(src) != nullptr;
}

std::unordered_map<std::string, std::unordered_map<int32_t, HOOK_ID>> filteredHookIds;
std::unordered_map<std::string, HOOK_ID> hookIds;

void OnSceneInitHandler(s8 sceneId, s8 spawnNum) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnSceneInit";
    payload["hook"]["sceneNum"] = sceneId;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnItemGiveHandler(u8 item) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnItemGive";
    payload["hook"]["itemId"] = item;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnOpenTextHandler(u16* textId, bool* loadFromMessageTable) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnOpenText";
    payload["hook"]["textId"] = *textId;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnActorInitHandler(void* refActor) {
    if (!Sail::Instance->isConnected)
        return;

    Actor* actor = (Actor*)refActor;
    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnActorInit";
    payload["hook"]["actorId"] = actor->id;
    payload["hook"]["params"] = actor->params;

    Sail::Instance->SendJsonToRemote(payload);
}

static void OnActorKillHandler(void* refActor) {
    if (!Sail::Instance->isConnected)
        return;

    Actor* actor = (Actor*)refActor;
    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnActorKill";
    payload["hook"]["actorId"] = actor->id;
    payload["hook"]["params"] = actor->params;

    Sail::Instance->SendJsonToRemote(payload);
}

static void OnSaveLoadHandler(int16_t fileNum) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnSaveLoad";
    payload["hook"]["fileNum"] = fileNum;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnFlagSetHandler(int16_t flagType, int16_t flag) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnFlagSet";
    payload["hook"]["flagType"] = flagType;
    payload["hook"]["flag"] = flag;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnFlagUnsetHandler(int16_t flagType, int16_t flag) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnFlagUnset";
    payload["hook"]["flagType"] = flagType;
    payload["hook"]["flag"] = flag;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnSceneFlagSetHandler(int16_t sceneNum, int16_t flagType, int16_t flag) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnSceneFlagSet";
    payload["hook"]["flagType"] = flagType;
    payload["hook"]["flag"] = flag;
    payload["hook"]["sceneNum"] = sceneNum;

    Sail::Instance->SendJsonToRemote(payload);
}

void OnSceneFlagUnsetHandler(int16_t sceneNum, int16_t flagType, int16_t flag) {
    if (!Sail::Instance->isConnected)
        return;

    nlohmann::json payload;
    payload["id"] = std::rand();
    payload["type"] = "hook";
    payload["hook"]["type"] = "OnSceneFlagUnset";
    payload["hook"]["flagType"] = flagType;
    payload["hook"]["flag"] = flag;
    payload["hook"]["sceneNum"] = sceneNum;

    Sail::Instance->SendJsonToRemote(payload);
}

void Sail::Enable() {
    Network::Enable(CVarGetString("gNetwork.Sail.Host", "127.0.0.1"), CVarGetInteger("gNetwork.Sail.Port", 43384));
}

#define HANDLE_ID_SUBSCRIBE(hookType)                                                                                 \
    {                                                                                                                 \
        if (eventName == #hookType) {                                                                                 \
            if (payload.contains("eventIdFilter")) {                                                                  \
                int32_t eventIdFilter = payload["eventIdFilter"].get<int32_t>();                                      \
                if (!filteredHookIds[eventName].contains(eventIdFilter)) {                                            \
                    filteredHookIds[eventName][eventIdFilter] =                                                       \
                        GameInteractor::Instance->RegisterGameHookForID<GameInteractor::hookType>(eventIdFilter,      \
                                                                                                  hookType##Handler); \
                }                                                                                                     \
            } else {                                                                                                  \
                if (!hookIds.contains(eventName)) {                                                                   \
                    hookIds[eventName] =                                                                              \
                        GameInteractor::Instance->RegisterGameHook<GameInteractor::hookType>(hookType##Handler);      \
                }                                                                                                     \
            }                                                                                                         \
            responsePayload["status"] = "success";                                                                    \
        }                                                                                                             \
    }

#define HANDLE_SUBSCRIBE(hookType)                                                                           \
    {                                                                                                        \
        if (eventName == #hookType) {                                                                        \
            if (!hookIds.contains(eventName)) {                                                              \
                hookIds[eventName] =                                                                         \
                    GameInteractor::Instance->RegisterGameHook<GameInteractor::hookType>(hookType##Handler); \
            }                                                                                                \
            responsePayload["status"] = "success";                                                           \
        }                                                                                                    \
    }

#define HANDLE_ID_UNSUBSCRIBE(hookType)                                                                         \
    {                                                                                                           \
        if (eventName == #hookType) {                                                                           \
            if (payload.contains("eventIdFilter")) {                                                            \
                int32_t eventIdFilter = payload["eventIdFilter"].get<int32_t>();                                \
                if (filteredHookIds[eventName].contains(eventIdFilter)) {                                       \
                    GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::hookType>(                \
                        filteredHookIds[eventName][eventIdFilter]);                                             \
                    filteredHookIds[eventName].erase(eventIdFilter);                                            \
                }                                                                                               \
            } else {                                                                                            \
                if (hookIds.contains(eventName)) {                                                              \
                    GameInteractor::Instance->UnregisterGameHook<GameInteractor::hookType>(hookIds[eventName]); \
                    hookIds.erase(eventName);                                                                   \
                }                                                                                               \
            }                                                                                                   \
            responsePayload["status"] = "success";                                                              \
        }                                                                                                       \
    }

#define HANDLE_UNSUBSCRIBE(hookType)                                                                        \
    {                                                                                                       \
        if (eventName == #hookType) {                                                                       \
            if (hookIds.contains(eventName)) {                                                              \
                GameInteractor::Instance->UnregisterGameHook<GameInteractor::hookType>(hookIds[eventName]); \
                hookIds.erase(eventName);                                                                   \
            }                                                                                               \
            responsePayload["status"] = "success";                                                          \
        }                                                                                                   \
    }

void Sail::OnIncomingJson(nlohmann::json payload) {
    nlohmann::json responsePayload;
    responsePayload["type"] = "result";
    responsePayload["status"] = "failure";

    try {
        if (!payload.contains("id")) {
            SPDLOG_ERROR("[Sail] Received payload without ID");
            SendJsonToRemote(responsePayload);
            return;
        }

        responsePayload["id"] = payload["id"];

        if (!payload.contains("type")) {
            SPDLOG_ERROR("[Sail] Received payload without type");
            SendJsonToRemote(responsePayload);
            return;
        }

        std::string payloadType = payload["type"].get<std::string>();

        if (payloadType == "command") {
            if (!payload.contains("command")) {
                SPDLOG_ERROR("[Sail] Received command payload without command");
                SendJsonToRemote(responsePayload);
                return;
            }

            std::string command = payload["command"].get<std::string>();
            std::reinterpret_pointer_cast<Ship::ConsoleWindow>(
                Ship::Context::GetInstance()->GetWindow()->GetGui()->GetGuiWindow("Console"))
                ->Dispatch(command);
            responsePayload["status"] = "success";
            SendJsonToRemote(responsePayload);
            return;
        } else if (payloadType == "effect") {
            if (!payload.contains("effect") || !payload["effect"].contains("type")) {
                SPDLOG_ERROR("[Sail] Received effect payload without effect type");
                SendJsonToRemote(responsePayload);
                return;
            }

            std::string effectType = payload["effect"]["type"].get<std::string>();

            // Special case for "command" effect, so we can also run commands from the `simple_twitch_sail` script
            if (effectType == "command") {
                if (!payload["effect"].contains("command")) {
                    SPDLOG_ERROR("[Sail] Received command effect payload without command");
                    SendJsonToRemote(responsePayload);
                    return;
                }

                std::string command = payload["effect"]["command"].get<std::string>();
                std::reinterpret_pointer_cast<Ship::ConsoleWindow>(
                    Ship::Context::GetInstance()->GetWindow()->GetGui()->GetGuiWindow("Console"))
                    ->Dispatch(command);
                responsePayload["status"] = "success";
                SendJsonToRemote(responsePayload);
                return;
            }

            if (effectType != "apply" && effectType != "remove") {
                SPDLOG_ERROR("[Sail] Received effect payload with unknown effect type: {}", effectType);
                SendJsonToRemote(responsePayload);
                return;
            }

            if (gPlayState == NULL) {
                responsePayload["status"] = "try_again";
                SendJsonToRemote(responsePayload);
                return;
            }

            GameInteractionEffectBase* giEffect = EffectFromJson(payload["effect"]);
            if (giEffect) {
                GameInteractionEffectQueryResult result;
                if (effectType == "remove") {
                    if (IsType<RemovableGameInteractionEffect>(giEffect)) {
                        result = dynamic_cast<RemovableGameInteractionEffect*>(giEffect)->Remove();
                    } else {
                        result = GameInteractionEffectQueryResult::NotPossible;
                    }
                } else {
                    result = giEffect->Apply();
                }

                if (result == GameInteractionEffectQueryResult::Possible) {
                    responsePayload["status"] = "success";
                } else if (result == GameInteractionEffectQueryResult::TemporarilyNotPossible) {
                    responsePayload["status"] = "try_again";
                }
                delete giEffect;
                SendJsonToRemote(responsePayload);
                return;
            }
        } else if (payloadType == "subscribe") {
            if (!payload.contains("eventName")) {
                SPDLOG_ERROR("[Sail] Received subscribe payload without eventName");
                SendJsonToRemote(responsePayload);
                return;
            }

            std::string eventName = payload["eventName"].get<std::string>();

            HANDLE_ID_SUBSCRIBE(OnSceneInit);
            HANDLE_ID_SUBSCRIBE(OnItemGive);
            HANDLE_ID_SUBSCRIBE(OnActorInit);
            HANDLE_ID_SUBSCRIBE(OnActorKill);
            HANDLE_SUBSCRIBE(OnFlagSet);
            HANDLE_SUBSCRIBE(OnFlagUnset);
            HANDLE_SUBSCRIBE(OnSceneFlagSet);
            HANDLE_SUBSCRIBE(OnSceneFlagUnset);
            HANDLE_SUBSCRIBE(OnSaveLoad);
            HANDLE_ID_SUBSCRIBE(OnOpenText);

            responsePayload["status"] = "success";
            SendJsonToRemote(responsePayload);
            return;
        } else if (payloadType == "unsubscribe") {
            if (!payload.contains("eventName")) {
                SPDLOG_ERROR("[Sail] Received unsubscribe payload without eventName");
                SendJsonToRemote(responsePayload);
                return;
            }

            std::string eventName = payload["eventName"].get<std::string>();

            HANDLE_ID_UNSUBSCRIBE(OnSceneInit);
            HANDLE_ID_UNSUBSCRIBE(OnItemGive);
            HANDLE_ID_UNSUBSCRIBE(OnActorInit);
            HANDLE_ID_UNSUBSCRIBE(OnActorKill);
            HANDLE_UNSUBSCRIBE(OnFlagSet);
            HANDLE_UNSUBSCRIBE(OnFlagUnset);
            HANDLE_UNSUBSCRIBE(OnSceneFlagSet);
            HANDLE_UNSUBSCRIBE(OnSceneFlagUnset);
            HANDLE_UNSUBSCRIBE(OnSaveLoad);
            HANDLE_ID_UNSUBSCRIBE(OnOpenText);

            SendJsonToRemote(responsePayload);
            return;
        } else if (payloadType == "query") {
            if (!payload.contains("query")) {
                SPDLOG_ERROR("[Sail] Received query payload without query");
                SendJsonToRemote(responsePayload);
                return;
            }

            std::string query = payload["query"].get<std::string>();

            if (query == "gameTime") {
                if (gPlayState == NULL) {
                    responsePayload["status"] = "try_again";
                    SendJsonToRemote(responsePayload);
                    return;
                }

                responsePayload["status"] = "success";
                responsePayload["day"] = gSaveContext.save.day;
                responsePayload["time"] = gSaveContext.save.time;
                SendJsonToRemote(responsePayload);
                return;
            } else if (query == "timeSpeed") {
                if (gPlayState == NULL) {
                    responsePayload["status"] = "try_again";
                    SendJsonToRemote(responsePayload);
                    return;
                }

                // rTimeSpeed: the scene-driven base rate (0 in menus/some scenes, normally 3 during
                // gameplay). timeSpeedOffset: what TimeSpeedModifier sets. effectiveTimeSpeed: the
                // actual clock units added per logic tick (what Environment_UpdateTime uses), i.e.
                // rTimeSpeed + timeSpeedOffset, or 0 if rTimeSpeed itself is 0 - this is the one to
                // watch to know how fast the clock is really moving right now.
                responsePayload["status"] = "success";
                responsePayload["rTimeSpeed"] = R_TIME_SPEED;
                responsePayload["timeSpeedOffset"] = gSaveContext.save.timeSpeedOffset;
                responsePayload["effectiveTimeSpeed"] = Environment_GetTimeSpeed(gPlayState);
                SendJsonToRemote(responsePayload);
                return;
            }

            SPDLOG_ERROR("[Sail] Unknown query: {}", query);
            SendJsonToRemote(responsePayload);
            return;
        } else {
            SPDLOG_ERROR("[Sail] Unknown payload type: {}", payloadType);
            SendJsonToRemote(responsePayload);
            return;
        }

        // If we get here, something went wrong, send the failure response
        SPDLOG_ERROR("[Sail] Failed to handle remote JSON, sending failure response");
        SendJsonToRemote(responsePayload);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("[Sail] Exception handling remote JSON: {}", e.what());
    } catch (...) { SPDLOG_ERROR("[Sail] Unknown exception handling remote JSON"); }
}

GameInteractionEffectBase* Sail::EffectFromJson(nlohmann::json payload) {
    if (!payload.contains("name")) {
        return nullptr;
    }

    std::string name = payload["name"].get<std::string>();

    // A missing/short "parameters" array must not silently fall back to zero-initialized
    // parameters: for effects like GiveItem/RemoveItem, parameter 0 == 0 means Ocarina of Time
    // (ITEM_OCARINA_OF_TIME is 0x00), and for SetPlayerHealth it means instant death.
    auto hasParameters = [&](size_t count) {
        return payload.contains("parameters") && payload["parameters"].is_array() &&
               payload["parameters"].size() >= count;
    };

    if (name == "FillMagic") {
        return new GameInteractionEffect::FillMagic();
    } else if (name == "EmptyMagic") {
        return new GameInteractionEffect::EmptyMagic();
    } else if (name == "ModifyRupees") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::ModifyRupees();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "RemoveItem") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::RemoveItem();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "GiveItem") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::GiveItem();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "ModifyHealth") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::ModifyHealth();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "SetPlayerHealth") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::SetPlayerHealth();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "ModifyHeartContainers") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::ModifyHeartContainers();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "FreezePlayer") {
        return new GameInteractionEffect::FreezePlayer();
    } else if (name == "PlayerInvincibility") {
        return new GameInteractionEffect::PlayerInvincibility();
    } else if (name == "KnockbackPlayer") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::KnockbackPlayer();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "MoonCrash") {
        return new GameInteractionEffect::MoonCrash();
    } else if (name == "TeleportPlayer") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::TeleportPlayer();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        return effect;
    } else if (name == "ShowTextbox") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::ShowTextbox();
        effect->message = payload["parameters"][0].get<std::string>();
        return effect;
    } else if (name == "SpeedModifier") {
        if (!hasParameters(3)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::SpeedModifier();
        effect->mode = payload["parameters"][0].get<int32_t>();
        effect->toggle = payload["parameters"][1].get<int32_t>();
        effect->value = payload["parameters"][2].get<float>();
        return effect;
    } else if (name == "TimeSpeedModifier") {
        if (!hasParameters(1)) {
            return nullptr;
        }
        auto effect = new GameInteractionEffect::TimeSpeedModifier();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        if (hasParameters(2)) {
            effect->parameters[1] = payload["parameters"][1].get<int32_t>();
        }
        return effect;
    } else if (name == "SetTime") {
        if (!hasParameters(2)) {
            return nullptr;
        }
        // parameters[0] = day (1-3 for the three in-game days), parameters[1] = time of day as a
        // u16 clock value (0x0000-0xFFFF). e.g. day 1 + CLOCK_TIME(6, 0) == dawn of the first day.
        auto effect = new GameInteractionEffect::SetTime();
        effect->parameters[0] = payload["parameters"][0].get<int32_t>();
        effect->parameters[1] = payload["parameters"][1].get<int32_t>();
        return effect;
    } else if (name == "RestartCycle") {
        return new GameInteractionEffect::RestartCycle();
    } else if (name == "SetCVar") {
        if (!hasParameters(2)) {
            return nullptr;
        }
        // parameters[0] = CVar name (e.g. "gEnhancements.Cutscenes.SkipStoryCutscenes"),
        // parameters[1] = integer value to set (0 to disable, non-zero to enable a toggle).
        auto effect = new GameInteractionEffect::SetCVar();
        effect->cvar = payload["parameters"][0].get<std::string>();
        effect->value = payload["parameters"][1].get<int32_t>();
        return effect;
    } else {
        SPDLOG_INFO("[Sail] Unknown effect name: {}", name);
        return nullptr;
    }
}

void Sail::OnConnected() {
    RegisterHooks();
}

void Sail::OnDisconnected() {
    RegisterHooks();
}

#define HANDLE_ID_UNREGISTER(hookType)                                                       \
    if (eventName == #hookType) {                                                            \
        GameInteractor::Instance->UnregisterGameHookForID<GameInteractor::hookType>(hookId); \
    }

#define HANDLE_UNREGISTER(hookType)                                                     \
    if (eventName == #hookType) {                                                       \
        GameInteractor::Instance->UnregisterGameHook<GameInteractor::hookType>(hookId); \
    }

void Sail::RegisterHooks() {
    COND_HOOK(OnGameStateMainStart, isConnected, []() { Sail::Instance->ProcessIncomingPackets(); });

    if (!isConnected) {
        // Each hook type owns its own unregister queue, so cleanup has to dispatch to the exact
        // hook type it was registered under rather than a single stand-in type.
        for (auto& [eventName, hookId] : hookIds) {
            HANDLE_UNREGISTER(OnFlagSet);
            HANDLE_UNREGISTER(OnFlagUnset);
            HANDLE_UNREGISTER(OnSceneFlagSet);
            HANDLE_UNREGISTER(OnSceneFlagUnset);
            HANDLE_UNREGISTER(OnSaveLoad);
            HANDLE_UNREGISTER(OnOpenText);
        }
        hookIds.clear();

        for (auto& [eventName, filteredHookId] : filteredHookIds) {
            for (auto& [eventIdFilter, hookId] : filteredHookId) {
                HANDLE_ID_UNREGISTER(OnSceneInit);
                HANDLE_ID_UNREGISTER(OnItemGive);
                HANDLE_ID_UNREGISTER(OnActorInit);
                HANDLE_ID_UNREGISTER(OnActorKill);
                HANDLE_ID_UNREGISTER(OnOpenText);
            }
        }
        filteredHookIds.clear();
    }
}
