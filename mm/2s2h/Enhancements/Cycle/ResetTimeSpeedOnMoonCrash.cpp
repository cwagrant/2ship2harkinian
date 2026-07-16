#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"

extern "C" {
#include "variables.h"
}

// The TimeSpeedModifier effect (used by external tooling to accelerate the clock) leaves
// gSaveContext.save.timeSpeedOffset at whatever it was last set to. Sram_SaveEndOfCycle would
// normally reset this to 0 on a real Song of Time reset, but the moon-crash path only calls that
// function if the separate, player-facing "Save on Moon Crash" enhancement (or rando glitchless
// logic) is enabled - see MoonCrashSave.cpp - so without this, an accelerated clock stays
// accelerated even after the crash, regardless of that unrelated setting.
static void RegisterResetTimeSpeedOnMoonCrash() {
    COND_HOOK(BeforeMoonCrash, true, []() { gSaveContext.save.timeSpeedOffset = 0; });
}

static RegisterShipInitFunc initFunc(RegisterResetTimeSpeedOnMoonCrash);
