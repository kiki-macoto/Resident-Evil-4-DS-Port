#include <nds.h>
#include <string.h>
#include "logo.h"

#if __has_include("logo_bin.h")
#include "logo_bin.h"
#define HAVE_LOGO 1
#else
#define HAVE_LOGO 0
#endif

#ifndef LOGO_HOLD
#define LOGO_HOLD 60
#endif
#ifndef LOGO_FADE
#define LOGO_FADE 3
#endif

static int logo_on;
static uint32_t dispcnt, dispcnt_sub;
static uint16_t sub_back;

static void fade(int from, int to)
{
    for (int l = from; l != to; l += to > from ? 1 : -1)
    {
        REG_MASTER_BRIGHT = REG_MASTER_BRIGHT_SUB = l ? (1u << 14 | (uint32_t)l) : 0;
        for (int v = 0; v < LOGO_FADE; v++)
            swiWaitForVBlank();
    }
    REG_MASTER_BRIGHT = REG_MASTER_BRIGHT_SUB = to ? (1u << 14 | (uint32_t)to) : 0;
}

void logo_show(void)
{
#if HAVE_LOGO
    REG_MASTER_BRIGHT = REG_MASTER_BRIGHT_SUB = 1u << 14 | 16;
    dispcnt = REG_DISPCNT;
    dispcnt_sub = REG_DISPCNT_SUB;
    sub_back = BG_PALETTE_SUB[0];
    REG_DISPCNT_SUB = MODE_0_2D;
    BG_PALETTE_SUB[0] = 0x7FFF;
    vramSetBankC(VRAM_C_LCD);
    memcpy(VRAM_C, logo_bin, logo_bin_size < 256 * 192 * 2 ? logo_bin_size : 256 * 192 * 2);
    REG_DISPCNT = 0x00020000 | (2u << 18);
    logo_on = 1;
    fade(16, 0);
#endif
}

void logo_end(void)
{
    if (!logo_on)
        return;
    for (int i = 0; i < LOGO_HOLD; i++)
        swiWaitForVBlank();
    fade(0, 16);
    memset(VRAM_C, 0, 128 * 1024);
    REG_DISPCNT = dispcnt | (REG_DISPCNT & ~(0xFu << 16));
    REG_DISPCNT_SUB = dispcnt_sub;
    BG_PALETTE_SUB[0] = sub_back;
    vramSetBankC(VRAM_C_SUB_BG);
    REG_MASTER_BRIGHT = REG_MASTER_BRIGHT_SUB = 0;
    logo_on = 0;
}
