#ifndef NETWORK_SAIL_H
#define NETWORK_SAIL_H
#ifdef __cplusplus

#include "2s2h/Network/Network.h"
#include "2s2h/GameInteractor/GameInteractionEffect.h"

class Sail : public Network {
  private:
    void RegisterHooks();
    GameInteractionEffectBase* EffectFromJson(nlohmann::json payload);

  public:
    static Sail* Instance;

    void Enable();
    void OnIncomingJson(nlohmann::json payload);
    void OnConnected();
    void OnDisconnected();
};

#endif // __cplusplus
#endif // NETWORK_SAIL_H
