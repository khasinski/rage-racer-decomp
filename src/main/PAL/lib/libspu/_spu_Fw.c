#include "psyq/spu.h"
#include "psyq/spu_internal.h"

long _spu_Fw(long addr, long size) {
    if (g_SpuTransferByIo == 0) {
        _spu_t(2, g_SpuTransferStartAddr << _spu_mem_mode_unitM);
        _spu_t(1);
        _spu_t(3, addr, size);
    } else {
        _spu_writeByIO(addr, size);
    }

    return size;
}

long _spu_Fr(long addr, long size) {
    _spu_t(2, g_SpuTransferStartAddr << _spu_mem_mode_unitM);
    _spu_t(0);
    _spu_t(3, addr, size);

    return size;
}

void _spu_FsetRXX(long reg, u_long value, long use_mem_shift) {
    if (use_mem_shift == 0) {
        g_SpuRegBase->raw[reg] = value;
    } else {
        g_SpuRegBase->raw[reg] = value >> _spu_mem_mode_unitM;
    }
}

long _spu_FsetRXXa(long reg, u_long value) {
    u_long shifted;

    if (g_SpuMemMode != 0 && value % g_SpuMemModeUnit != 0) {
        value += g_SpuMemModeUnit;
        value &= ~_spu_mem_mode_plus;
    }
    shifted = value >> _spu_mem_mode_unitM;
    switch (reg) {
    case -1:
        return shifted & 0xFFFF;
    case -2:
        return value;
    default:
        g_SpuRegBase->raw[reg] = shifted;
        return value;
    }
}

long _spu_FgetRXXa(long reg, long raw) {
    u_short value = ((u_short *)g_SpuRegBase)[reg];

    if (raw == -1) {
        return value;
    }
    return value << _spu_mem_mode_unitM;
}
