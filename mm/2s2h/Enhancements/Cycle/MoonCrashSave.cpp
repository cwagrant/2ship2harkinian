#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"
#include "2s2h/Enhancements/Saving/SavingEnhancements.h"
#include "2s2h/Rando/Rando.h"

extern "C" {
#include "variables.h"
}

#define CVAR_NAME "gEnhancements.Cycle.SaveOnMoonCrash"
#define CVAR CVarGetInteger(CVAR_NAME, 0)

void RegisterMoonCrashSave() {
    COND_HOOK(BeforeMoonCrash, CVAR || IS_RANDO, []() {
        if (CVAR || (IS_RANDO && RANDO_SAVE_OPTIONS[RO_LOGIC] == RO_LOGIC_GLITCHLESS)) {
            SavingEnhancements_AdvancePlaytime();
            // Sram_SaveEndOfCycle doesn't sanitize playerForm/equippedMask, so if the player is
            // mid-transformation (e.g. Fierce Deity) right as the moon crashes, this snapshot -
            // which Sram_ResetSaveFromMoonCrash later restores verbatim once the crash cutscene
            // finishes - would bake that transformation in permanently. The cutscene's own
            // CS_MISC_PLAYER_FORM_HUMAN/RESTORED commands only affect the transient in-cutscene
            // visual state, not this persisted snapshot, so it has to be reset here explicitly,
            // same as RestartCycle does for the day-transition path.
            gSaveContext.save.playerForm = PLAYER_FORM_HUMAN;
            gSaveContext.save.equippedMask = PLAYER_MASK_NONE;
            Sram_SaveEndOfCycle(gPlayState);
            // Sram_SaveEndOfCycle sets day=0 (a momentary bookkeeping value, never meant to
            // persist - see RestartCycle's doc comment for why), but this snapshot gets reloaded
            // verbatim by Sram_ResetSaveFromMoonCrash (a raw memcpy, no DayTelop/cutscene
            // correction applied), so whatever's captured here is exactly what the player lands on
            // after the crash. Commit day=1/dawn before writing, same as RestartCycle does.
            gSaveContext.save.day = 1;
            gSaveContext.save.time = CLOCK_TIME(6, 0);
            func_8014546C(&gPlayState->sramCtx);
            if (gSaveContext.fileNum != 0xFF) {
                Sram_SetFlashPagesDefault(&gPlayState->sramCtx,
                                          gFlashSaveStartPages[gSaveContext.fileNum * FLASH_SAVE_MAIN_MULTIPLIER],
                                          gFlashSpecialSaveNumPages[gSaveContext.fileNum * FLASH_SAVE_MAIN_MULTIPLIER]);
                Sram_StartWriteToFlashDefault(&gPlayState->sramCtx);
            }
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterMoonCrashSave, { CVAR_NAME, "IS_RANDO" });
