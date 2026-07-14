#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"

#define CVAR_NAME "gCheats.TimeContinuesWhilePaused"
#define CVAR CVarGetInteger(CVAR_NAME, 0)

void RegisterTimeContinuesWhilePaused() {
    COND_VB_SHOULD(VB_PAUSE_STOPS_TIME, CVAR, { *should = false; });
    // Keep the on-screen clock visible too; otherwise time would be advancing invisibly while paused.
    COND_VB_SHOULD(VB_PAUSE_HIDES_CLOCK, CVAR, { *should = false; });
}

static RegisterShipInitFunc initFunc(RegisterTimeContinuesWhilePaused, { CVAR_NAME });
