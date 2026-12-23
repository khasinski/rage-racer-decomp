#include "common.h"
#include "game/render.h"
#include "game/track.h"

void LoadEnvironmentCue(GameEnvironmentCue *cue) {
    g_EnvironmentColors.fields.fogEnabled = 1;

    g_EnvironmentColors.fields.slots[0].to = cue->colors[0];
    g_EnvironmentColors.fields.slots[0].from = g_EnvironmentColors.fields.slots[0].cur;
    g_EnvironmentColors.fields.slots[1].to = cue->colors[1];
    g_EnvironmentColors.fields.slots[1].from = g_EnvironmentColors.fields.slots[1].cur;
    g_EnvironmentColors.fields.slots[2].to = cue->colors[2];
    g_EnvironmentColors.fields.slots[2].from = g_EnvironmentColors.fields.slots[2].cur;
    g_EnvironmentColors.fields.slots[3].to = cue->colors[3];
    g_EnvironmentColors.fields.slots[3].from = g_EnvironmentColors.fields.slots[3].cur;
    g_EnvironmentColors.fields.slots[4].to = cue->colors[4];
    g_EnvironmentColors.fields.slots[4].from = g_EnvironmentColors.fields.slots[4].cur;
    g_EnvironmentColors.fields.slots[5].to = cue->colors[5];
    g_EnvironmentColors.fields.slots[5].from = g_EnvironmentColors.fields.slots[5].cur;
    g_EnvironmentColors.fields.slots[6].to = cue->colors[6];
    g_EnvironmentColors.fields.slots[6].from = g_EnvironmentColors.fields.slots[6].cur;
    g_EnvironmentColors.fields.slots[7].to = cue->colors[7];
    g_EnvironmentColors.fields.slots[7].from = g_EnvironmentColors.fields.slots[7].cur;
    g_EnvironmentColors.fields.slots[8].to = cue->colors[8];
    g_EnvironmentColors.fields.slots[8].from = g_EnvironmentColors.fields.slots[8].cur;

    g_EnvironmentColors.fields.lerpDuration = cue->duration;
    g_EnvironmentModePrev = g_EnvironmentColors.fields.mode;
    g_EnvironmentColors.fields.mode = cue->mode;
    g_EnvironmentColors.fields.spareLerp = !(cue->spareTarget & 0x8000);
    if (g_EnvironmentColors.fields.spareLerp != 0) {
        g_EnvironmentColors.fields.spareFrom = g_EnvironmentColors.fields.slots[0].cur.bytes.unused;
        g_EnvironmentColors.fields.spareTo = cue->spareTarget;
    }
    if (g_EnvironmentColors.fields.mode == 4) {
        g_IsEnvironmentMode4 = 1;
    } else {
        g_IsEnvironmentMode4 = 0;
    }
}
