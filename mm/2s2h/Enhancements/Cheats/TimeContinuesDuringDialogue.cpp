#include <libultraship/bridge/consolevariablebridge.h>
#include "2s2h/GameInteractor/GameInteractor.h"
#include "2s2h/ShipInit.hpp"

extern "C" {
#include "variables.h"
}

#define CVAR_NAME "gCheats.TimeContinuesDuringDialogue"
#define CVAR CVarGetInteger(CVAR_NAME, 0)

// Delay after a textbox closes before the accumulated time actually catches up, so the jump
// doesn't land in the same frame as the dialogue-close transition itself. In real frames, not
// scaled by any time-speed multiplier - this is UI pacing, not in-game time.
#define CATCH_UP_DELAY_FRAMES 50 // ~2.5 seconds at 20fps

// Upper bound on how much in-game time a single catch-up can apply, matching the scale of
// vanilla's own existing Environment_SetTimeJump usages (e.g. z_en_nb.c's 120-minute jump), so a
// textbox (or chain of them) left open a very long time can't skip multiple in-game days at once.
#define MAX_CATCH_UP_MINUTES 120.0f

bool sWasMsgOpen = false;
s32 sMsgOpenFrames = 0;
s32 sCatchUpDelayTimer = 0;
f32 sPendingCatchUpMinutes = 0.0f;

void RegisterTimeContinuesDuringDialogue() {
    // Reset in case the cheat was toggled off mid-dialogue or mid-delay.
    sWasMsgOpen = false;
    sMsgOpenFrames = 0;
    sCatchUpDelayTimer = 0;
    sPendingCatchUpMinutes = 0.0f;

    COND_HOOK(OnGameStateMainStart, CVAR, []() {
        if (gPlayState == NULL) {
            return;
        }

        bool isMsgOpen = gPlayState->msgCtx.msgMode != MSGMODE_NONE;

        if (isMsgOpen) {
            sMsgOpenFrames++;
            // Hold off applying the pending catch-up while another textbox is (still) open.
            sCatchUpDelayTimer = 0;
        } else if (sWasMsgOpen) {
            // Textbox just closed this frame: bank the time it was open and (re)start the delay.
            f32 minutes = TIME_TO_MINUTES_F((f32)sMsgOpenFrames * Environment_GetTimeSpeed(gPlayState));
            sPendingCatchUpMinutes = CLAMP_MAX(sPendingCatchUpMinutes + minutes, MAX_CATCH_UP_MINUTES);
            sMsgOpenFrames = 0;
            sCatchUpDelayTimer = CATCH_UP_DELAY_FRAMES;
        } else if (sCatchUpDelayTimer != 0) {
            sCatchUpDelayTimer--;
            if ((sCatchUpDelayTimer == 0) && (sPendingCatchUpMinutes > 0.0f)) {
                // Environment_SetTimeJump()/Environment_JumpForwardInTime() only gets consumed from
                // Environment_Init() on a scene/room (re)load, so it wouldn't apply promptly here -
                // write the clock directly instead, the same way Environment_JumpForwardInTime does.
                gSaveContext.save.time = CURRENT_TIME + (u16)CLOCK_TIME_F(0, sPendingCatchUpMinutes);
                sPendingCatchUpMinutes = 0.0f;
            }
        }

        sWasMsgOpen = isMsgOpen;
    });
}

static RegisterShipInitFunc initFunc(RegisterTimeContinuesDuringDialogue, { CVAR_NAME });
