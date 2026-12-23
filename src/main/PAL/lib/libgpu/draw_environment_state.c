#include "common.h"
#include "psyq/gpu.h"
#include "psyq/gpu_internal.h"

DrawEnv *GetDrawEnv(DrawEnv *env) {
    MemCopy((u_char *)env, (u_char *)&g_DrawEnvCache, sizeof(DrawEnv));
    return env;
}
