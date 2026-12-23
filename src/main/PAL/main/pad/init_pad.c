#include "common.h"
#include "game/state.h"
#include "game/input_internal.h"
#include "game/render.h"

/* BIOS InitPAD over the two pad buffers, then StartPAD. The 1.0 release
 * hands the BIOS 0x10-byte buffers; 1.1 grew them to the 0x28-byte layout
 * every later build keeps. */
void GameInitPad(void) {
#if !defined(VERSION_JAP10)
    InitPad(g_PadBuffers, 0x28, g_PadBuffers + 0x28, 0x28);
#else
    InitPad(g_PadBuffers, 0x10, g_PadBuffers + 0x10, 0x10);
#endif
    StartPad();
}

/* Installs the two selected presets into the live mapping UpdatePadState reads:
 * the pad's eight masks first, then the NeGcon's eight. */
void LoadPadButtonMapping(s32 mapping0, s32 mapping1) {
    s32 i;

    for (i = 0; i < 8; i++) {
        g_PadButtonMapping[i] = g_PadButtonPresets[mapping0][i];
        g_PadButtonMapping[i + 8] = g_NegconButtonPresets[mapping1][i];
    }
}

/* Re-applies the button mapping from the two saved selections. */
void ApplyPadButtonMapping(void) {
    LoadPadButtonMapping(g_PadMappingIndex, g_NegconMappingIndex);
}

void UpdatePadState(void) {
    u8 *raw = g_PadBuffers;
    PadState *pad = &g_PadState;
    s32 buttons;
    s32 right;
    s32 direction;
    s32 range;
    s16 neutral;
    s16 offset;
    s16 steer;
    s16 maxRight;
    s16 maxLeft;

    pad->status = raw[0];
    g_PadType = g_PadBufferType;
    if (raw[0] != 0) {
        g_PadErrorState = PAD_ERROR_STATE_DISCONNECTED;
        g_PadValidateCountdown = 0x22;
        g_PadErrorHoldBits |= 0x10;
    } else {
        if (g_PadValidateCountdown != 0) {
            g_PadValidateCountdown = g_PadValidateCountdown - 1;
            if (g_PadBufferType == 0x23) {
                buttons = ~(g_PadBufferButtonsLow | (g_PadBufferButtonsHigh << 8));
                if ((buttons & 0x5000) == 0x5000 || (buttons & 0xA000) == 0xA000 ||
                    (buttons & 0x1C4) != 0) {
                    g_PadErrorState = PAD_ERROR_STATE_INVALID_INPUT;
                    g_PadValidateCountdown = 0x22;
                    g_PadErrorHoldBits |= 0x10;
                }
            }
        }
    }
    g_PadErrorHoldBits = g_PadErrorHoldBits >> 1;
    if (g_PadErrorHoldBits != 0) {
        raw[1] = 0;
        pad->type = 0;
    } else {
        g_PadErrorState = PAD_ERROR_STATE_NONE;
    }
    if (raw[1] == 0x41) {
        pad->prevHeld = pad->held;
        pad->held = ~((raw[2] << 8) | raw[3]);
        pad->pressed = pad->held & ~pad->prevHeld;
        right = (pad->held >> 13) & 1;
        direction = right;
        range = g_NegconSteerRange[g_NegconMaxTwist];
        pad->twist = ((pad->held & PAD_LEFT) ? (direction - 1) * range : direction * range) + 0x80;
        pad->buttonI = (pad->held & PAD_CROSS) ? 0x6A : 0;
        pad->buttonII = (pad->held & PAD_SQUARE) ? 0x6A : 0;
        pad->buttonL = (pad->held & PAD_L1) ? 0x6A : 0;
    } else if (raw[1] == 0x23) {
        pad->prevHeld = pad->held;
        pad->held = ~((raw[2] << 8) | raw[3]);
        pad->twist = raw[4];
        pad->buttonI = raw[5] - g_NegconNeutral[0];
        pad->buttonII = raw[6] - g_NegconNeutral[1];
        pad->buttonL = raw[7] - g_NegconNeutral[2];
        if (pad->buttonI < 0) {
            pad->buttonI = 0;
        }
        if (pad->buttonII < 0) {
            pad->buttonII = 0;
        }
        if (pad->buttonL < 0) {
            pad->buttonL = 0;
        }
        if (pad->twist >= 0xA3) {
            pad->held |= PAD_RIGHT;
        }
        if (pad->twist < 0x5E) {
            pad->held |= PAD_LEFT;
        }
        if (pad->buttonI >= 0x36) {
            pad->held |= PAD_CROSS;
        }
        if (pad->buttonII >= 0x36) {
            pad->held |= PAD_SQUARE;
        }
        if (pad->buttonL >= 0x36) {
            pad->held |= PAD_L1;
        }
        pad->pressed = pad->held & ~pad->prevHeld;
    } else {
        if (g_PadErrorState == PAD_ERROR_STATE_NONE) {
            g_PadErrorState = PAD_ERROR_STATE_INVALID_INPUT;
        }
        pad->status = 1;
        pad->held = 0;
        pad->pressed = 0;
        pad->pressedRepeat = 0;
        pad->twist = 0x80;
        pad->buttonI = 0;
        pad->buttonII = 0;
        pad->buttonL = 0;
    }
    pad->pressedRepeat = 0;
    pad->pressedRepeat = pad->held & ~g_PadPrevHeld;
    if (pad->held != 0 && pad->held == g_PadPrevHeld) {
        if (g_PadRepeatTimer[0] == 0x1E) {
            pad->pressedRepeat = pad->pressedRepeat | pad->held;
        }
        g_PadRepeatTimer[0] = (g_PadRepeatTimer[0] < 0x24) ? (g_PadRepeatTimer[0] + 1) : 0x1E;
    } else {
        g_PadRepeatTimer[0] = 0;
    }
    g_PadPrevHeld = pad->held;
    neutral = g_NegconSteerNeutral + 0x80;
    offset = pad->twist - neutral;
    if (offset > 0) {
        steer = offset - g_NegconSteerDeadZone[g_NegconSteerPlay][0];
        if (steer < 0) {
            steer = 0;
        }
        maxRight = g_NegconSteerRange[g_NegconMaxTwist];
        if (steer > maxRight) {
            steer = maxRight;
        }
    } else {
        steer = offset + g_NegconSteerDeadZone[g_NegconSteerPlay][0];
        if (steer > 0) {
            steer = 0;
        }
        maxLeft = g_NegconSteerRange[g_NegconMaxTwist];
        if (steer < -maxLeft) {
            steer = -maxLeft;
        }
    }
    pad->steer = steer;
    if (pad->buttonI >= 0x6B) {
        pad->buttonI = 0x6A;
    }
    if (pad->buttonII >= 0x6B) {
        pad->buttonII = 0x6A;
    }
    if (pad->buttonL >= 0x6B) {
        pad->buttonL = 0x6A;
    }
}
