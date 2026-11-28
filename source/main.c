// Hallway 100 - Nintendo 3DS platform layer (raw framebuffer; no GPU libraries needed)
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

static void logm(const char *m) { FILE *f = fopen("sdmc:/hallway100_log.txt", "a"); if (f) { fputs(m, f); fputc(10, f); fclose(f); } }
static const char *SAVEFILE = "sdmc:/hallway100.sav";

int main(void) {
    logm("--- launch ---");
    gfxInitDefault(); gfxSet3D(false); osSetSpeedupEnable(true);
    logm("gfx ok");
    game_init((uint32_t)osGetTime());
    { Save tmp; FILE *f = fopen(SAVEFILE, "rb"); if (f) { if (fread(&tmp, sizeof tmp, 1, f) == 1 && tmp.magic == sv.magic) sv = tmp; fclose(f); } }
    bool isNew = false; APT_CheckNew3DS(&isNew);
    int q = isNew ? 0 : 1; game_set_quality(q);       // slower (old 3DS / 2DS) models start at a lighter quality
    logm(isNew ? "new 3DS" : "old 3DS / 2DS"); logm("init ok");
    u64 last = osGetTime(); float avg = 20.f; int lowCnt = 0, hiCnt = 0, frames = 0; bool first = true;
    while (aptMainLoop()) {
        hidScanInput();
        Input in; in.down = hidKeysDown(); in.held = hidKeysHeld();
        touchPosition tp; hidTouchRead(&tp); in.tx = tp.px; in.ty = tp.py;
        circlePosition cp; hidCircleRead(&cp); in.cx = cp.dx; in.cy = cp.dy;
        u64 now = osGetTime(); float dt = (float)(now - last); last = now; if (dt < 1.f) dt = 16.7f; if (dt > 100.f) dt = 100.f;
        int n = (int)(dt / 16.7f + .5f); if (n < 1) n = 1; if (n > 3) n = 3;      // keep game speed constant even at 30 fps
        for (int k = 0; k < n && !g_quit; k++) { game_update(&in); in.down = 0; }
        if (g_quit) break;
        u16 w, h;
        game_draw_top(gfxGetFramebuffer(GFX_TOP, GFX_LEFT, &w, &h));
        game_draw_bottom(gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &w, &h));
        gfxFlushBuffers(); gfxSwapBuffers();
        if (first) { first = false; logm("first frame ok"); }
        if (g_saveDirty) { g_saveDirty = 0; FILE *f = fopen(SAVEFILE, "wb"); if (f) { fwrite(&sv, sizeof sv, 1, f); fclose(f); } }
        gspWaitForVBlank();
        avg = avg * .92f + dt * .08f; frames++;                                  // adaptive quality: lower detail if frames take too long
        if (avg > 24.f) { if (q < 2 && ++lowCnt > 20) { q++; game_set_quality(q); lowCnt = 0; char b[48]; snprintf(b, sizeof b, "quality down -> %d (avg %.1f ms)", q, avg); logm(b); } } else lowCnt = 0;
        if (avg < 15.5f) { if (q > 0 && ++hiCnt > 400) { q--; game_set_quality(q); hiCnt = 0; } } else hiCnt = 0;
        if (frames % 900 == 0) { char b[48]; snprintf(b, sizeof b, "avg %.1f ms quality %d", avg, q); logm(b); }
    }
    logm("exiting normally");
    gfxExit();
    return 0;
}
