// Hallway 100 - original first-person survival horror for 3DS. Platform independent core.
#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXW 13
#define MAXH 24
static int RW = 9, RH = 18;
#define MW RW
#define MH RH
#define LX (RW / 2 + .5f)
#define LAST_ROOM 100
#define SAVEMAGIC 0x48393030
#define ENDLESS (diff == 3)
#define NACH 20
#define NMON 20
#define NENT 25
#define PI 3.14159265f

Save sv; int g_saveDirty = 0;
enum { TITLE, BESTIARY, ACHS, CARD, PLAY, OPENING, EVENT, DEAD, WIN, UPGR };
enum { S_FOOT, S_DOOR, S_COIN, S_HURT, S_HEART, S_STING, S_HIDE, S_BUY, S_ACH, S_OK, S_BAD, S_BELL, S_TICK, S_CLICK, S_WIN, S_DEATH, S_DRONE };
static int sq[24], sqn; static void snd(int id) { if (sqn < 24) sq[sqn++] = id; }
int game_next_sound(void) { if (sqn == 0) return -1; int id = sq[0]; for (int i = 1; i < sqn; i++) sq[i - 1] = sq[i]; sqn--; return id; }
#define NUPG 6
static const char *UPN[NUPG] = { "TOUGH", "MARATHONER", "PICKPOCKET", "KEEN SENSES", "PACKRAT", "EAGLE EYE" };
static const char *UPD[NUPG] = { "+1 STARTING LIFE", "SPRINT DRAINS LESS", "+25% GOLD FROM EVERYTHING", "MORE REACTION TIME", "START WITH BANDAGE + BATTERY", "FLASHLIGHT LASTS LONGER" };
static const int UPMAX[NUPG] = { 2, 3, 3, 3, 2, 2 }, UPCOST[NUPG][3] = { {10,25,0}, {8,16,24}, {10,20,35}, {8,16,24}, {12,24,0}, {8,16,0} };
static bool casino, runActive; static int reel[3], reelF[3], spinT, betSel = 10, shake, bossPhase, bossRun, lastStars; static float stepAcc;

static int state = TITLE, afterCard = PLAY;
static int ev, room = 1, t, fr, dodged, gold, lives = 3, maxLives = 3, diff = 1, sel;
static int inv[6], battery = 100;
#define bandages inv[0]
#define shields inv[1]
#define skeletons inv[2]
static bool boots, magnet, ducking; static int speedT, candleT, streak, shopPage, quality; static float stillX, stillY;
static bool lantern, hourglass, luckyCoin, locked, hasKey, dark, shop, chest, chestOpen, fountain, fountainUsed, hiding, pendingEvent;
static int lockType, drawer[3], mash, taps, warnLen = 150, hideCool;
static bool opened[3], pat[3], cur[3];
static uint32_t snareKey, galeKey = K_LEFT, bseq[8];
static int blen = 4, bpos, btime = 100, btimeMax = 100;
static char msg[64]; static int msgT, flash, achT, stKind, stx, sty;
static const char *achText = "";
static float px_ = 4.5f, py_ = 15.5f, pa = -PI / 2, bobPh, doorOpen, fade;
static bool moving, usedInput, light, eyesClosed, paused, hudOff;
static float stamina = 100; static int tutT, coinsRun, BAND[300]; int g_quit = 0;
typedef struct { float x, y; int type; bool on; } Pick; static Pick pk[6]; static int npk;
static const int FURN[5] = { 8, 9, 10, 12, 11 };
static uint8_t map[MAXH][MAXW]; static bool looted[MAXH][MAXW];
static uint32_t rs = 1;
static int rnd(int n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (int)(rs % (uint32_t)n); }

static float adiff(float a, float b); static bool solidAt(float x, float y);
static const char *FLOORS[5] = { "THE MANOR", "THE LIBRARY", "THE GREENHOUSE", "THE CELLAR", "THE VOID" };
static const char *FLORE[5] = { "An old house that forgot its owners.", "Books whisper if you stand too still.", "Plants grow where no sun has been.", "Damp stone. Dripping. Something below.", "The hallway ends. The dark does not." };
static const char *DIFFN[4] = { "EASY - 5 LIVES", "NORMAL - 3 LIVES", "HARD - 1 LIFE", "ENDLESS" };
static const char *EVN[NMON] = { "THE LURKER", "THE GLARE", "THE SNARE", "THE WHISPERER", "THE SKITTER", "THE MIMIC", "THE FLOOD", "THE DEVOURER", "THE PENDULUM", "THE GALE", "THE STILL ONE", "THE SWARM", "THE DIMMER", "THE CHOIR", "THE BURROWER", "THE METRONOME", "THE LEECH", "THE PUPPETEER", "THE TOLLER", "THE ANGLER" };
static const char *EVT[NMON] = { "It rushes down the hall. HIDE in a closet!", "A giant eye stares. HOLD L: close eyes.", "A trap button flashes. Press it in time.", "It listens. Do NOT move or press anything.", "It scuttles at you. MASH A 12 times!", "The closet is a lie. Do NOT hide!", "Water rises. TAP the touch screen 10x.", "Hide in a closet AND hold L.", "Press A when the marker is in the green.", "Wind howls. HOLD the arrow shown.", "It moves when unseen. Keep FACING it!", "Bats! HOLD DOWN to duck.", "Lights die. HOLD SELECT: shine your light!", "Its song pulls you in. SPRINT away!", "Cracks spread. Get AWAY from the spot!", "Tick, tock. PRESS A exactly on each beat.", "It clamps on. Shake it off: LEFT, RIGHT...", "Watch its hands, then copy the moves.", "The bell tolls. FREEZE when it rings!", "A glowing lure. Do NOT stare at it!" };
static const char *EVH[NMON] = { "RUN TO A CLOSET! (A)", "CLOSE YOUR EYES! HOLD L", "WATCH THE BUTTON PROMPT!", "FREEZE! DO NOTHING!", "GET READY TO MASH A!", "DON'T HIDE! STAY OUT!", "TAP THE TOUCH SCREEN!", "HIDE IN CLOSET + HOLD L!", "TIME YOUR PRESS OF A!", "BRACE AGAINST THE WIND!", "KEEP IT IN VIEW! TURN!", "DUCK! HOLD DOWN!", "BLACKOUT! USE YOUR LIGHT!", "RUN FROM THE SONG! SPRINT!", "MOVE AWAY FROM THE CRACKS!", "PRESS A ON EVERY BEAT!", "SHAKE IT OFF! ALTERNATE L/R!", "WATCH, THEN COPY THE MOVES!", "FREEZE WHEN THE BELL RINGS!", "LOOK AWAY FROM THE LIGHT!" };
static const char *BOSSN[5] = { "THE HOLLOW BUTLER", "THE ARCHIVIST", "THE GARDENER", "THE DROWNED KING", "THE VOID WARDEN" };
static const char *ACHN[NACH] = { "FIRST STEPS", "SURVIVOR", "BUTLER DOWN", "SHOPPER", "SKELETON CREW", "GREEN THUMB", "RICH", "GHOST HUNTER", "ESCAPE ARTIST", "HARD MODE HERO", "NEVER ENDING", "REFRESHED", "PUZZLE MASTER", "TREASURE HUNTER", "COLLECTOR", "HIGH ROLLER", "ENRAGED", "UPGRADED", "MUTANT", "STAR COLLECTOR" };
static const char *ACHD[NACH] = { "Reach room 2", "Dodge 10 monsters in one run", "Beat the first boss", "Buy an item", "Use a skeleton key", "Reach the Greenhouse", "Hold 100 gold", "See every monster", "Beat the game", "Beat the game on HARD", "Reach room 120 in Endless", "Use a fountain", "Solve a lever lock", "Open a treasure chest", "Collect 25 coins in one run", "Hit a casino jackpot", "Finish a boss second phase", "Buy a permanent upgrade", "Reach room 25 with a mutator on", "Earn 100 stars in total" };
static const char *NOTES[30] = { "Wallpaper peels in the shape of a door.", "Scratched: 'Don't trust the quiet.'", "A child's drawing of this hall, crooked.", "The air smells like wet pennies.", "A clock ticks, but there are no clocks.", "A note: 'The closet is safe. Mostly.'", "Your footsteps echo a half-second late.", "A cold draft slips under the next door.", "Dust shows no footprints but yours.", "A music box plays one note, then stops.", "The lights hum a tune you almost know.", "Someone has rearranged the furniture.", "Sign: 'Please keep the doors shut.'", "You swear the painting blinked.", "Wet footprints lead into the wall.", "The hall feels longer than before.", "A voice in the wall counts down.", "Candle wax drips from the ceiling.", "A coin in the carpet. It is warm.", "The door numbers don't match the rooms.", "A mirror shows the room, but not you.", "A faucet drips in perfect rhythm.", "Sticky note: 'Count your lives.'", "The shadows lean toward the door.", "A fly circles the lamp. Only thing alive.", "The floor creaks: three, then two.", "A tiny door in the baseboard is bricked.", "You taste static at the back of your throat.", "Whoever lived here left in a hurry.", "The next door opens a crack. Then shuts." };
static const int FLC[5][3] = { {70,48,36}, {56,40,30}, {60,72,52}, {60,62,68}, {30,20,48} };
static const int CEC[5][3] = { {84,74,66}, {46,36,30}, {96,124,124}, {40,42,48}, {16,10,28} };
static const uint32_t BK[8] = { K_A, K_B, K_X, K_Y, K_UP, K_DOWN, K_LEFT, K_RIGHT };
static const uint32_t SK[7] = { K_X, K_Y, K_R, K_UP, K_DOWN, K_LEFT, K_RIGHT };

// ---------------------------------------------------------------- framebuffer + font
static uint8_t *FB; static int SW = 400;
static inline void pxl(int x, int y, int r, int g, int b) { if ((unsigned)x >= (unsigned)SW || (unsigned)y >= 240u) return; uint8_t *p = FB + (x * 240 + 239 - y) * 3; p[0] = b; p[1] = g; p[2] = r; }
static inline void pxa(int x, int y, int r, int g, int b, int a) { if ((unsigned)x >= (unsigned)SW || (unsigned)y >= 240u) return; uint8_t *p = FB + (x * 240 + 239 - y) * 3; p[0] = (p[0] * (255 - a) + b * a) / 255; p[1] = (p[1] * (255 - a) + g * a) / 255; p[2] = (p[2] * (255 - a) + r * a) / 255; }
static void box(int x, int y, int w, int h, int r, int g, int b, int a) { for (int j = y < 0 ? 0 : y; j < y + h && j < 240; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < SW; i++) { if (a >= 255) pxl(i, j, r, g, b); else pxa(i, j, r, g, b, a); } }
#define G(a,b,c,d,e) (uint16_t)(((a)<<12)|((b)<<9)|((c)<<6)|((d)<<3)|(e))
static const char CS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!.:/-%+?<>,'()=*_#";
static const uint16_t GL[] = { G(0,0,0,0,0), G(2,5,7,5,5), G(6,5,6,5,6), G(3,4,4,4,3), G(6,5,5,5,6), G(7,4,6,4,7), G(7,4,6,4,4), G(3,4,5,5,3), G(5,5,7,5,5), G(7,2,2,2,7), G(1,1,1,5,2), G(5,5,6,5,5), G(4,4,4,4,7), G(5,7,7,5,5), G(6,5,5,5,5), G(2,5,5,5,2), G(6,5,6,4,4), G(2,5,5,6,3), G(6,5,6,5,5), G(3,4,2,1,6), G(7,2,2,2,2), G(5,5,5,5,7), G(5,5,5,5,2), G(5,5,7,7,5), G(5,5,2,5,5), G(5,5,2,2,2), G(7,1,2,4,7),
    G(7,5,5,5,7), G(2,6,2,2,7), G(6,1,2,4,7), G(6,1,2,1,6), G(5,5,7,1,1), G(7,4,6,1,6), G(3,4,7,5,7), G(7,1,2,2,2), G(7,5,7,5,7), G(7,5,7,1,6),
    G(2,2,2,0,2), G(0,0,0,0,2), G(0,2,0,2,0), G(1,1,2,4,4), G(0,0,7,0,0), G(5,1,2,4,5), G(0,2,7,2,0), G(6,1,2,0,2), G(1,2,4,2,1), G(4,2,1,2,4), G(0,0,0,2,4), G(2,2,0,0,0), G(1,2,2,2,1), G(4,2,2,2,4), G(0,7,0,7,0), G(5,2,7,2,5), G(0,0,0,0,7), G(5,7,5,7,5) };
static int tw(const char *s, int sc) { return (int)strlen(s) * 4 * sc; }
static void txt(const char *s, int x, int y, int sc, int r, int g, int b) {
    for (; *s; s++, x += 4 * sc) {
        char c = *s; if (c >= 'a' && c <= 'z') c -= 32;
        const char *q = c ? strchr(CS, c) : 0; uint16_t gl = GL[q ? q - CS : 0];
        for (int row = 0; row < 5; row++) for (int col = 0; col < 3; col++) if ((gl >> (12 - 3 * row)) & (4 >> col)) box(x + col * sc, y + row * sc, sc, sc, r, g, b, 255);
    }
}
static void txts(const char *s, int x, int y, int sc, int r, int g, int b) { txt(s, x + sc, y + sc, sc, 0, 0, 0); txt(s, x, y, sc, r, g, b); }
static void txtc(const char *s, int cx, int y, int sc, int r, int g, int b) { txts(s, cx - tw(s, sc) / 2, y, sc, r, g, b); }

// ---------------------------------------------------------------- textures (procedural, 64x64)
static uint8_t TEX[18][64 * 64 * 3];
static uint32_t hsh(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static int nz(int x, int y, int s) { return (int)(hsh((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)s * 83492791u) & 255); }
static int c8(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static void tset(int t_, int u, int v, int r, int g, int b) { uint8_t *p = &TEX[t_][(v * 64 + u) * 3]; p[0] = c8(r * 13 / 10); p[1] = c8(g * 13 / 10); p[2] = c8(b * 13 / 10); }
static void gen_textures(void) {
    for (int v = 0; v < 64; v++) for (int u = 0; u < 64; u++) {
        int n = nz(u, v, 1) % 13 - 6, r, g, b;
        r = 112; g = 88; b = 66; if ((u / 8) & 1) { r += 9; g += 7; b += 6; }                      // 0 manor
        if (v < 4) { r -= 30; g -= 25; b -= 20; }
        else if (v > 42) { r = 86; g = 58; b = 40; if (v == 43 || v == 44 || v == 58 || v == 59 || u % 16 == 0) { r -= 24; g -= 18; b -= 12; } }
        else if (v >= 14 && v <= 34 && u >= 24 && u <= 40) { if (u < 27 || u > 37 || v < 17 || v > 31) { r = 150; g = 110; b = 50; } else { r = 60 + u * 2; g = 80 + v; b = 120; } }
        tset(0, u, v, r + n, g + n, b + n);
        { int row = v / 21, vy = v % 21; uint32_t s = (uint32_t)(u / 4 + row * 13);                  // 1 library
          if (vy >= 19) { r = 70; g = 45; b = 28; } else { r = 60 + (int)(hsh(s) & 127); g = 40 + (int)(hsh(s * 3) & 95); b = 40 + (int)(hsh(s * 7) & 95); if (vy < 2) { r -= 30; g -= 30; b -= 30; } if (u % 4 == 3) { r -= 25; g -= 25; b -= 25; } }
          tset(1, u, v, r, g, b); }
        r = 60; g = 100; b = 70; if (u % 16 < 2 || v % 16 < 2) { r = 40; g = 60; b = 50; } if (nz(u, v, 5) > 235) { r = 90; g = 170; b = 80; } if (((u + v) / 9) % 4 == 0) { r += 10; g += 14; b += 10; }   // 2 greenhouse
        tset(2, u, v, r + n / 2, g + n / 2, b + n / 2);
        { int row = v / 8, off = (row & 1) * 8, bu = (u + off) % 16; int var = (int)(hsh((uint32_t)((u + off) / 16 + row * 7)) % 40) - 20;   // 3 cellar bricks
          if (v % 8 == 0 || bu == 0) { r = 50; g = 52; b = 58; } else { r = 95 + var + n; g = 100 + var + n; b = 110 + var + n; } tset(3, u, v, r, g, b); }
        { float s = sinf(u * .2f + v * .13f) * 8; r = 36 + (int)s; g = 22; b = 64 + (int)(s * 1.5f); if (nz(u, v, 9) > 247) { r = 255; g = 240; b = 255; } tset(4, u, v, r, g, b); }  // 4 void
        { r = 130; g = 84; b = 42;                                                                    // 5 door
          if (u < 4 || u > 59 || v < 3) { r = 50; g = 32; b = 18; }
          else { int pu = (u - 8) % 28, pv = (v - 8) % 28; if (u >= 8 && u <= 56 && v >= 8 && v <= 58 && pu < 21 && pv < 23 && (u < 29 || u >= 36) && (v < 31 || v >= 36)) { r -= 14; g -= 10; b -= 6; if (pu < 2 || pv < 2) { r -= 28; g -= 22; b -= 14; } if (pu > 18 || pv > 20) { r += 20; g += 14; b += 8; } } }
          if ((u - 50) * (u - 50) + (v - 34) * (v - 34) < 12) { r = 230; g = 200; b = 80; } tset(5, u, v, r + n / 2, g + n / 2, b + n / 2); }
        { r = 74; g = 48; b = 34; if (u == 31 || u == 32) { r = 30; g = 20; b = 14; } if (v >= 8 && v <= 20 && v % 3 == 0 && ((u >= 8 && u <= 26) || (u >= 38 && u <= 56))) { r = 20; g = 12; b = 8; }   // 6 closet
          if ((u == 28 || u == 36) && v >= 32 && v <= 38) { r = 210; g = 180; b = 70; } tset(6, u, v, r + n / 2, g + n / 2, b + n / 2); }
        { r = 104; g = 68; b = 42; int dv = v - 6; if (dv >= 0 && dv < 57 && u >= 6 && u <= 57) { int d = dv % 19; if (d == 0 || d == 16 || u == 6 || u == 57) { r -= 36; g -= 26; b -= 16; } if (d == 8 && u >= 26 && u <= 37) { r = 215; g = 180; b = 70; } } tset(7, u, v, r + n, g + n, b + n); }   // 7 cabinet
        { int row = v / 16, vy = v % 16; if (u < 3 || u > 60 || vy >= 14) { r = 60; g = 38; b = 24; } else { uint32_t sd = (uint32_t)(u / 4 + row * 17 + 5); r = 70 + (int)(hsh(sd) & 127); g = 40 + (int)(hsh(sd * 3) & 90); b = 40 + (int)(hsh(sd * 7) & 90); if (vy < 2) { r -= 30; g -= 30; b -= 30; } if (u % 4 == 3) { r -= 25; g -= 25; b -= 25; } } tset(9, u, v, r, g, b); }
        { if (v > 38) { r = 124; g = 66; b = 40; if (v == 39 || v == 62) { r -= 40; g -= 20; b -= 10; } if (u < 3 || u > 60) { r -= 30; g -= 16; b -= 10; } } else { r = 30 + nz(u, v, 3) % 50; g = 100 + nz(u, v, 4) % 90; b = 40 + nz(u, v, 6) % 40; if (nz(u, v, 11) > 230) { r = 220; g = 70; b = 120; } } tset(10, u, v, r, g, b); }
        { int fc = ((u / 8) + (v / 8)) & 3; r = 70 + fc * 25; g = 30 + fc * 12; b = 140 + fc * 30; if (u % 8 == 0 || v % 8 == 0) { r += 60; g += 50; b += 70; } tset(11, u, v, r, g, b); }
        { r = 104; g = 70; b = 40; if (u % 8 == 0) { r -= 40; g -= 28; b -= 16; } if ((v > 6 && v < 10) || (v > 52 && v < 56) || (v > 28 && v < 32)) { r = 70; g = 72; b = 80; } tset(12, u, v, r + n, g + n, b + n); }
        { r = 112; g = 82; b = 46; if (v % 16 == 0) { r -= 40; g -= 30; b -= 18; } if (abs(u - v) < 3 || abs(u + v - 63) < 3) { r = 80; g = 56; b = 30; } tset(8, u, v, r + n, g + n, b + n); }   // 8 crate
    }
}

static void gen_variants(void) {   // alternate colourways of each floor's wall texture (indices 13..17)
    static const int MIX[5][3] = { {55,85,60}, {80,70,110}, {120,90,70}, {110,90,80}, {150,70,90} };
    for (int f = 0; f < 5; f++) for (int i = 0; i < 64 * 64; i++) for (int k = 0; k < 3; k++) TEX[13 + f][i * 3 + k] = (uint8_t)c8(TEX[f][i * 3 + k] * MIX[f][k] / 100);
}
// ---------------------------------------------------------------- world
static int floorOf(int r) { int f = (r - 1) / 20; return f < 0 ? 0 : (f > 4 ? 4 : f); }
static int bossNo(void) { int n = room / 20 - 1; return n < 0 ? 0 : n; }
static int bonus(void) { return sv.upg[3] * 10 + (lantern ? 30 : 0) + (hourglass ? 30 : 0) + (diff == 0 ? 25 : (diff == 2 ? -15 : 0)); }
static int pendPos(int tt) { int p = (tt * 5) % 400; return p > 200 ? 400 - p : p; }
static void setMsg(const char *s) { strncpy(msg, s, sizeof msg - 1); msg[sizeof msg - 1] = 0; msgT = 170; }
static void ach(int i) { if ((sv.ach >> i) & 1) return; sv.ach |= 1 << i; achText = ACHN[i]; achT = 220; g_saveDirty = 1; snd(S_ACH); }
static int gg(int g) { int pct = 100 + 25 * sv.upg[2] + ((sv.mods & 2) ? 100 : 0); return g * pct / 100; }
static void addGold(int g) { gold += gg(g); snd(S_COIN); }
static void awardStars(bool win) { if (!runActive) return; runActive = false; int c = 0; for (int k = 0; k < 3; k++) if ((sv.mods >> k) & 1) c++; int s = (room / 5 + bossRun * 2 + (win ? 25 : 0)) * (100 + 50 * c) / 100; lastStars = s; sv.stars += s; sv.starsTotal += s; if (sv.starsTotal >= 100) ach(19); g_saveDirty = 1; }
static const char *keyName(uint32_t k) {
    switch (k) { case K_A: return "A"; case K_B: return "B"; case K_X: return "X"; case K_Y: return "Y"; case K_R: return "R"; case K_L: return "L"; case K_UP: return "UP"; case K_DOWN: return "DOWN"; case K_LEFT: return "LEFT"; case K_RIGHT: return "RIGHT"; default: return "?"; }
}
static int nclosets, closets[4][4], layout, nprops, wallVar, doorX, startX, startY, forceLayout = -1, pathN, pathCell[96][2];
typedef struct { float x, y; int type; } Prop; static Prop props[12];
static bool pm[MAXH][MAXW]; static int bdist[MAXH][MAXW];
static int litFrames, leechCount, leechLast, puppetLen, puppetPos, stare, tintId; static uint32_t puppetSeq[6]; static int tintP[3] = { 100, 100, 100 };
static float chasePts[64][2]; static int chaseN; static float chX, chY, burX = -99, burY = -99; static int beatIdx;
static void bfs(int sx, int sy) {   // distance field over free cells (map == 0); -1 = unreachable
    static int qx[MAXW * MAXH], qy[MAXW * MAXH]; for (int y = 0; y < MAXH; y++) for (int x = 0; x < MAXW; x++) bdist[y][x] = -1;
    if (sx < 0 || sy < 0 || sx >= RW || sy >= RH || map[sy][sx]) return; int hd = 0, tl = 0; qx[tl] = sx; qy[tl++] = sy; bdist[sy][sx] = 0;
    while (hd < tl) { int x = qx[hd], y = qy[hd++]; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) { int nx = x + DX[k], ny = y + DY[k]; if (nx < 0 || ny < 0 || nx >= RW || ny >= RH || map[ny][nx] || bdist[ny][nx] >= 0) continue; bdist[ny][nx] = bdist[y][x] + 1; qx[tl] = nx; qy[tl++] = ny; } }
}
static void buildChase(float fx, float fy, float tx, float ty) {   // path along the floor from (fx,fy) to (tx,ty)
    bfs((int)tx, (int)ty); int cx = (int)fx, cy = (int)fy; chaseN = 0; chasePts[chaseN][0] = fx; chasePts[chaseN++][1] = fy;
    if (cx < 0 || cy < 0 || cx >= RW || cy >= RH || bdist[cy][cx] < 0) { chasePts[chaseN][0] = tx; chasePts[chaseN++][1] = ty; return; }
    while (bdist[cy][cx] > 0 && chaseN < 62) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] == bdist[cy][cx] - 1) { cx = nx; cy = ny; break; } }
        chasePts[chaseN][0] = cx + .5f; chasePts[chaseN++][1] = cy + .5f; }
    chasePts[chaseN - 1][0] = tx; chasePts[chaseN - 1][1] = ty;
}
static void chaseAt(float sp, float *x, float *y) { if (sp < 0) sp = 0; if (sp > 1) sp = 1; float f = sp * (chaseN - 1); int i = (int)f; if (i >= chaseN - 1) i = chaseN - 2; if (i < 0) { *x = chasePts[0][0]; *y = chasePts[0][1]; return; } float u = f - i; *x = chasePts[i][0] + (chasePts[i + 1][0] - chasePts[i][0]) * u; *y = chasePts[i][1] + (chasePts[i + 1][1] - chasePts[i][1]) * u; }
static void fillRect(int x0, int y0, int x1, int y1, int t_) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (x > 0 && y > 0 && x < RW - 1 && y < RH - 1) map[y][x] = (uint8_t)t_; }
static void layoutBlocks(int L) {
    int cx = RW / 2, W = RW, H = RH;
    switch (L) {
        case 1: for (int y = 4; y < H - 5; y += 3) { map[y][cx - 2] = 2; map[y][cx + 2] = 2; } break;                              // pillared hall
        case 2: { int np = 2 + (H >= 20); for (int i = 0; i < np; i++) { int y = H * (i + 1) / (np + 1), g0 = (i & 1) ? 1 : W - 3; for (int x = 1; x < W - 1; x++) if (x < g0 || x >= g0 + 2) map[y][x] = 1; } break; }   // zigzag partitions
        case 3: { int bw = W / 2 - 1, bh = H / 2, side = rnd(2); if (!side) fillRect(1, 1, bw, bh, 1); else fillRect(W - 1 - bw, 1, W - 2, bh, 1); if (rnd(2)) { if (!side) fillRect(W - 1 - bw, H - 1 - bh, W - 2, H - 2, 1); else fillRect(1, H - 1 - bh, bw, H - 2, 1); } break; }   // L / S shapes
        case 4: { int g1 = 5 + rnd(3), g2 = H - 9 + rnd(3); for (int y = 3; y < H - 4; y++) map[y][cx] = 1; map[g1][cx] = 0; map[g1 + 1][cx] = 0; map[g2][cx] = 0; map[g2 + 1][cx] = 0; break; }   // split wings
        case 5: { float rx = (W - 2) / 2.f, ry = (H - 2) / 2.f; for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) { float dx = (x + .5f - W / 2.f) / rx, dy = (y + .5f - H / 2.f) / ry; if (dx * dx + dy * dy > 1.f) map[y][x] = 1; } break; }   // round room
        case 6: { fillRect(1, 1, W - 2, H - 2, 1); for (int y = 1; y < H - 1; y++) for (int x = cx - 1; x <= cx + 1; x++) map[y][x] = 0;
                  for (int y0 = 3, k = 0; y0 < H - 5; y0 += 5, k++) { int dep = 2 + (k & 1); for (int y = y0; y < y0 + 3; y++) { for (int x = cx - 1 - dep; x < cx - 1; x++) if (x > 0) map[y][x] = 0; for (int x = cx + 2; x < cx + 2 + dep; x++) if (x < W - 1) map[y][x] = 0; } } break; }   // comb corridor + alcoves
        case 7: { int n = W * H / 20; for (int i = 0; i < n; i++) { int x = 2 + rnd(W - 5), y = 3 + rnd(H - 7); map[y][x] = 1; map[y][x + 1] = 1; if (rnd(2)) { map[y + 1][x] = 1; map[y + 1][x + 1] = 1; } } break; }   // scattered blocks
        case 8: fillRect(1, 1, cx - 2, H / 3, 1); fillRect(cx + 2, 1, W - 2, H / 3, 1); fillRect(1, H - 1 - H / 3, cx - 2, H - 2, 1); fillRect(cx + 2, H - 1 - H / 3, W - 2, H - 2, 1); break;   // plus / cross
        case 9: fillRect(3, 4, W - 4, H - 5, 1); break;                                                                                                                  // ring corridor
        case 10: for (int y = 4, r = 0; y < H - 4; y += 3, r++) for (int x = 2 + (r & 1) * 2; x < W - 2; x += 4) map[y][x] = 2; break;                                     // staggered pillars
        case 11: { fillRect(1, 1, W - 2, H - 2, 1); int flip = rnd(2); for (int y = 1; y < H - 1; y++) { int c = 1 + (y - 1) * (W - 6) / (H - 3); if (!flip) c = W - 4 - c; for (int dx = 0; dx < 4; dx++) { int x = c + dx; if (x > 0 && x < W - 1) map[y][x] = 0; } } break; }   // diagonal corridor
        case 12: { fillRect(1, 1, W - 2, H - 2, 1); for (int y = 1; y < H - 1; y++) for (int x = cx - 1; x <= cx + 1; x++) map[y][x] = 0;
                   for (int y0 = 2; y0 + 3 < H - 2; y0 += 6) { for (int y = y0; y < y0 + 4; y++) { for (int x = 1; x <= cx - 3; x++) map[y][x] = 0; for (int x = cx + 3; x < W - 1; x++) map[y][x] = 0; }
                       map[y0 + 1][cx - 2] = 0; map[y0 + 2][cx - 2] = 0; map[y0 + 1][cx + 2] = 0; map[y0 + 2][cx + 2] = 0; } break; }                                    // chambers off a hall
        case 13: fillRect(1, H / 2 - 2, cx - 2, H / 2 + 2, 1); fillRect(cx + 2, H / 2 - 2, W - 2, H / 2 + 2, 1); break;                                                     // hourglass
        default: break;
    }
}
static bool wallCand(int x, int y, int *ax, int *ay) {   // wall cell with exactly one reachable free neighbour
    if (map[y][x] != 1 || x < 0 || y < 0) return false; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int n = 0;
    for (int k = 0; k < 4; k++) { int nx = x + DX[k], ny = y + DY[k]; if (nx < 0 || ny < 0 || nx >= RW || ny >= RH) continue; if (map[ny][nx] == 0 && bdist[ny][nx] >= 2) { n++; *ax = nx; *ay = ny; } }
    return n == 1;
}
static int stax_ = -1, stay_ = -1;
static bool reachableAll(void) {
    bfs(startX, startY); if (bdist[1][doorX] < 0) return false;
    for (int i = 0; i < nclosets; i++) if (bdist[closets[i][3]][closets[i][2]] < 0) return false;
    if (stx >= 0 && bdist[stay_][stax_] < 0) return false; return true;
}

static void genRoom(void) {
    static const int WS[4] = { 7, 9, 11, 13 }, HS[5] = { 16, 18, 20, 22, 24 }; bool bossRoom = (room % 20 == 0);
    stKind = shop ? 2 : (locked && !hasKey ? 1 : (chest ? 3 : (fountain ? 4 : (casino ? 5 : 0))));
    { static const int TT[6][3] = { {100,100,100}, {100,86,66}, {66,82,100}, {70,100,76}, {100,56,56}, {86,66,100} }; int ti = bossRoom ? (rnd(2) ? 4 : 5) : (rnd(100) < 45 ? 0 : 1 + rnd(5)); tintId = ti; for (int k = 0; k < 3; k++) tintP[k] = TT[ti][k]; }
    for (int attempt = 0; attempt < 45; attempt++) {
        RW = WS[rnd(4)]; RH = HS[rnd(5)]; wallVar = rnd(2);
        int L = bossRoom ? 0 : (attempt > 30 ? 0 : (forceLayout >= 0 ? forceLayout : rnd(floorOf(room) == 0 ? 6 : 14))); if (!bossRoom && forceLayout < 0 && floorOf(room) == 0 && L >= 5 && rnd(2)) L = rnd(5);
        if (L >= 2 && RW < 9) RW = 9; if ((L == 6 || L == 8 || L == 9 || L == 12 || L == 13) && RW < 11) RW = 11; if (L == 9 && RH < 18) RH = 18; if (L == 12 && RH < 20) RH = 20; layout = L;
        memset(map, 0, sizeof map); memset(looted, 0, sizeof looted); memset(pm, 0, sizeof pm); nclosets = 0; stx = sty = -9; stax_ = stay_ = -1;
        for (int x = 0; x < RW; x++) { map[0][x] = 1; map[RH - 1][x] = 1; } for (int y = 0; y < RH; y++) { map[y][0] = 1; map[y][RW - 1] = 1; }
        layoutBlocks(L);
        int dc[MAXW], nd = 0, sc[MAXW], ns = 0; for (int x = 1; x < RW - 1; x++) { if (map[1][x] == 0) dc[nd++] = x; if (map[RH - 2][x] == 0) sc[ns++] = x; } if (!nd || !ns) continue;
        doorX = dc[rnd(nd)]; startX = sc[rnd(ns)]; startY = RH - 2; map[0][doorX] = 5;
        bfs(startX, startY); int pl = bdist[1][doorX]; if (pl < 0 || (L != 0 && pl < RH - 8)) continue;
        pathN = 0; { int cx = doorX, cy = 1; for (;;) { pm[cy][cx] = true; if (pathN < 96) { pathCell[pathN][0] = cx; pathCell[pathN][1] = cy; pathN++; } if (bdist[cy][cx] <= 0) break; static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int moved = 0;
            for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] == bdist[cy][cx] - 1) { cx = nx; cy = ny; moved = 1; break; } } if (!moved) break; } }
        static int cand[MAXW * MAXH][4]; int nc2 = 0;
        for (int y = 0; y < RH; y++) for (int x = 0; x < RW; x++) { int ax = 0, ay = 0; if (wallCand(x, y, &ax, &ay) && !(y == 0 && abs(x - doorX) <= 1)) { cand[nc2][0] = x; cand[nc2][1] = y; cand[nc2][2] = ax; cand[nc2][3] = ay; nc2++; } }
        for (int i = nc2 - 1; i > 0; i--) { int j = rnd(i + 1); for (int k = 0; k < 4; k++) { int tmp = cand[i][k]; cand[i][k] = cand[j][k]; cand[j][k] = tmp; } }
        int want = 3 + rnd(2);
        for (int i = 0; i < nc2 && nclosets < want; i++) { bool ok = true; for (int j = 0; j < nclosets; j++) if (abs(closets[j][0] - cand[i][0]) + abs(closets[j][1] - cand[i][1]) < 4) ok = false; if (!ok) continue;
            for (int k = 0; k < 4; k++) closets[nclosets][k] = cand[i][k]; map[cand[i][1]][cand[i][0]] = 3; nclosets++; }
        if (nclosets < 2) continue;
        int pick = -1; for (int i = 0; i < nc2 && pick < 0; i++) { int x = cand[i][0], y = cand[i][1]; if (map[y][x] != 1) continue; bool ok = true; for (int j = 0; j < nclosets; j++) if (abs(closets[j][0] - x) + abs(closets[j][1] - y) < 4) ok = false; if (ok && bdist[cand[i][3]][cand[i][2]] >= 3) pick = i; }
        if (stKind && pick < 0) continue;
        if (pick >= 0) { map[cand[pick][1]][cand[pick][0]] = 4; if (stKind) { stx = cand[pick][0]; sty = cand[pick][1]; stax_ = cand[pick][2]; stay_ = cand[pick][3]; } }
        int ncr = bossRoom ? 0 : (L == 0 ? 3 + rnd(5) : (L == 2 ? 5 : (L == 6 || L == 7 ? 2 : 3)));
        for (int i = 0; i < ncr; i++) { int x = 1 + rnd(RW - 2), y = 2 + rnd(RH - 4); if (map[y][x] || pm[y][x] || (x == startX && y == startY)) continue; bool near = false;
            for (int j = 0; j < nclosets; j++) if (abs(closets[j][2] - x) + abs(closets[j][3] - y) < 2) near = true; if (stx >= 0 && abs(stax_ - x) + abs(stay_ - y) < 2) near = true; if (near) continue;
            map[y][x] = 2; if (!reachableAll()) map[y][x] = 0; }
        if (!reachableAll()) continue;
        npk = 0; int np = 3 + rnd(4); for (int i = 0; i < np && npk < 6; i++) { int x = 1 + rnd(RW - 2), y = 2 + rnd(RH - 3); if (map[y][x] || bdist[y][x] < 1) continue; int r100 = rnd(100); pk[npk].x = x + .5f; pk[npk].y = y + .5f;
            pk[npk].type = (room >= 3 && r100 < 10) ? 1 : (r100 < 25 ? 2 : (room >= 15 && r100 < 32 ? 3 : 0)); pk[npk].on = true; npk++; }
        nprops = 0; for (int i = 3; i < pathN - 1 && nprops < 6; i += 4) { props[nprops].x = pathCell[i][0] + .5f; props[nprops].y = pathCell[i][1] + .5f; props[nprops].type = 3; nprops++; }
        for (int i = 0; i < 30 && nprops < 12; i++) { int x = 1 + rnd(RW - 2), y = 2 + rnd(RH - 3); if (map[y][x] || pm[y][x] || bdist[y][x] < 1) continue; bool wallNear = map[y][x - 1] == 1 || map[y][x + 1] == 1 || map[y - 1][x] == 1 || map[y + 1][x] == 1; if (!wallNear) continue;
            props[nprops].x = x + .5f; props[nprops].y = y + .5f; { static const int PT[7] = { 0, 1, 2, 4, 5, 6, 7 }; props[nprops].type = PT[rnd(7)]; } nprops++; }
        px_ = startX + .5f; py_ = startY + .5f; pa = atan2f(.5f - py_, doorX + .5f - px_); hiding = false; return;
    }
    // (unreachable in practice: layout 0 always succeeds) fallback: simple hall
    RW = 9; RH = 18; layout = 0; memset(map, 0, sizeof map); for (int x = 0; x < RW; x++) { map[0][x] = 1; map[RH - 1][x] = 1; } for (int y = 0; y < RH; y++) { map[y][0] = 1; map[y][RW - 1] = 1; }
    doorX = 4; startX = 4; startY = RH - 2; map[0][doorX] = 5; map[8][0] = 3; closets[0][0] = 0; closets[0][1] = 8; closets[0][2] = 1; closets[0][3] = 8; nclosets = 1; stx = sty = -9; stKind = 0; npk = 0; nprops = 0; pathN = 0;
    px_ = 4.5f; py_ = RH - 1.5f; pa = -PI / 2;
}
static void startBoss(void) { bossPhase = 0; ev = EV_BOSS; t = 0; state = EVENT; int bn = bossNo(); if (bn > 4) bn = 4; blen = 4 + bn; for (int i = 0; i < blen; i++) bseq[i] = BK[rnd(8)]; bpos = 0; btimeMax = 110 - bn * 10 + bonus() / 2; if (btimeMax < 40) btimeMax = 40; btime = btimeMax; }
static void beginEvent(int e) {
    ev = e; warnLen = 220 - room; if (warnLen < 130) warnLen = 130; warnLen += bonus(); if (sv.mods & 4) warnLen -= 25; if (warnLen < 90) warnLen = 90;
    if (ev == EV_SNARE) snareKey = SK[rnd(7)];
    if (ev == EV_GALE) galeKey = rnd(2) ? K_LEFT : K_RIGHT;
    if (ev == EV_STILL || ev == EV_CHOIR) { bfs((int)px_, (int)py_); int bx = -1, by = -1, cnt = 0, lo = ev == EV_STILL ? 6 : 7, hi = ev == EV_STILL ? 13 : 14;
        for (int y = 1; y < RH - 1; y++) for (int x = 1; x < RW - 1; x++) if (bdist[y][x] >= lo && bdist[y][x] <= hi) { cnt++; if (rnd(cnt) == 0) { bx = x; by = y; } }
        if (bx < 0) { int best = -1; for (int y = 1; y < RH - 1; y++) for (int x = 1; x < RW - 1; x++) if (bdist[y][x] > best) { best = bdist[y][x]; bx = x; by = y; } } if (bx < 0) { bx = startX; by = 2; }
        if (ev == EV_STILL) { stillX = bx + .5f; stillY = by + .5f; } else { chX = bx + .5f; chY = by + .5f; } }
    if (ev == EV_CHOIR) { static int pd[MAXH][MAXW]; bfs((int)px_, (int)py_); memcpy(pd, bdist, sizeof pd);   // only spawn the Choir where there is room to run away from it
        for (int tries = 0; tries < 30; tries++) { int cx2 = -1, cy2 = -1, cnt2 = 0; for (int y = 1; y < RH - 1; y++) for (int x = 1; x < RW - 1; x++) if (pd[y][x] >= 7 && pd[y][x] <= 14) { cnt2++; if (rnd(cnt2) == 0) { cx2 = x; cy2 = y; } } if (cx2 < 0) break;
            bfs(cx2, cy2); bool safe = false; for (int y = 0; y < RH && !safe; y++) for (int x = 0; x < RW; x++) if (pd[y][x] >= 0 && bdist[y][x] >= 8 && bdist[y][x] >= pd[y][x] + 6) { safe = true; break; }
            if (safe) { chX = cx2 + .5f; chY = cy2 + .5f; break; } } }
    if (ev == EV_BURROW) { burX = burY = -99; } if (ev == EV_METRO) beatIdx = 0; chaseN = 0;
    if (ev == EV_LEECH) { leechCount = 0; leechLast = -1; } if (ev == EV_DIM) litFrames = 0;
    if (ev == EV_PUPPET) { static const uint32_t PD[4] = { K_UP, K_DOWN, K_LEFT, K_RIGHT }; puppetLen = 4 + (floorOf(room) >= 3); for (int i = 0; i < puppetLen; i++) puppetSeq[i] = PD[rnd(4)]; puppetPos = 0; }
    if (ev == EV_ANGLER) { bfs((int)px_, (int)py_); int bx = -1, by = -1, cnt = 0, fx2 = -1, fy2 = -1; stare = 0;
        for (int y = 1; y < RH - 1; y++) for (int x = 1; x < RW - 1; x++) if (bdist[y][x] >= 5 && bdist[y][x] <= 12) { float dxs = x + .5f - px_, dys = y + .5f - py_, dd = hypotf(dxs, dys); if (dd < 4.f) continue; if (fx2 < 0) { fx2 = x; fy2 = y; }
            if (fabsf(adiff(atan2f(dys, dxs), pa)) > .7f) continue; bool los = true; int n2 = (int)(dd / .15f); for (int q = 1; q < n2; q++) if (solidAt(px_ + dxs * q / n2, py_ + dys * q / n2)) { los = false; break; } if (!los) continue; cnt++; if (rnd(cnt) == 0) { bx = x; by = y; } }
        if (bx < 0) { bx = fx2 >= 0 ? fx2 : startX; by = fy2 >= 0 ? fy2 : 2; } chX = bx + .5f; chY = by + .5f; }
    snd(S_STING); sv.seen |= 1 << ev; g_saveDirty = 1; mash = taps = 0; t = 0; state = EVENT;
    if ((sv.seen & ((1 << NMON) - 1)) == ((1 << NMON) - 1)) ach(7);
}
static void startEvent(void) {
    int f = floorOf(room), pool[32], n = 0;
    pool[n++] = EV_LURKER; pool[n++] = EV_LURKER;
    if (room >= 6) pool[n++] = EV_SNARE;
    if (room >= 10) pool[n++] = EV_GLARE;
    if (room >= 8) pool[n++] = EV_SWARM;
    if (room >= 12) pool[n++] = EV_STILL;
    if (room >= 14) pool[n++] = EV_DIM;
    if (room >= 16) pool[n++] = EV_METRO;
    if (room >= 18) pool[n++] = EV_CHOIR;
    if (room >= 22) pool[n++] = EV_BURROW;
    if (room >= 9) pool[n++] = EV_LEECH;
    if (room >= 11) pool[n++] = EV_TOLL;
    if (room >= 15) pool[n++] = EV_PUPPET;
    if (room >= 19) pool[n++] = EV_ANGLER;
    if (f >= 1) { pool[n++] = EV_WHISPER; pool[n++] = EV_SKITTER; }
    if (f >= 1 && room >= 25) pool[n++] = EV_PENDULUM;
    if (f >= 2) { pool[n++] = EV_MIMIC; pool[n++] = EV_GALE; }
    if (f >= 3) pool[n++] = EV_FLOOD;
    if (f >= 4) pool[n++] = EV_DEVOUR;
    beginEvent(pool[rnd(n)]);
}
static void enterRoom(void) {
    bool boss = (room % 20 == 0);
    t = 0; hasKey = false; chestOpen = false; fountainUsed = false; mash = taps = 0; hiding = false; hideCool = 0; pendingEvent = false; doorOpen = 0;
    shop = (room % 10 == 5);
    locked = !shop && ((room % 10 == 0 && !boss) || (room >= 5 && rnd(100) < 10));
    chest = !shop && !locked && !boss && rnd(100) < 15;
    fountain = !shop && !locked && !chest && !boss && room >= 8 && rnd(100) < 6;
    dark = floorOf(room) >= 1 && !shop && !boss && rnd(100) < 25; if ((sv.mods & 1) && !shop) dark = true;
    casino = !shop && !locked && !chest && !fountain && !boss && room % 10 == 7; spinT = 0;
    lockType = (floorOf(room) >= 1 && rnd(2)) ? 1 : 0;
    int k = rnd(3);
    for (int i = 0; i < 3; i++) { opened[i] = false; drawer[i] = (i == k) ? 1 : (rnd(2) ? 2 : 0); pat[i] = rnd(2); cur[i] = false; }
    if (!pat[0] && !pat[1] && !pat[2]) pat[rnd(3)] = true;
    genRoom(); fade = 1.0f; state = PLAY;
    if (rnd(100) < 25) setMsg(NOTES[rnd(30)]);
    if (boss) startBoss(); else if (!shop && room >= 3 && rnd(100) < ((sv.mods & 4) ? 70 : 40)) pendingEvent = true;
    if ((room - 1) % 20 == 0) { afterCard = state; state = CARD; t = 0; }
    if (room >= 2) ach(0);
    if (room >= 41) ach(5);
    if (ENDLESS && room >= 120) ach(10);
    if (room >= 25 && sv.mods) ach(18);
}
static void newGame(void) {
    maxLives = diff == 0 ? 5 : (diff == 2 ? 1 : 3); maxLives += sv.upg[0]; if (sv.mods & 2) maxLives = 1; lives = maxLives;
    room = 1; dodged = 0; gold = 0; memset(inv, 0, sizeof inv); boots = magnet = false; speedT = candleT = streak = shopPage = 0; lantern = hourglass = luckyCoin = false; bandages += sv.upg[4]; inv[3] += sv.upg[4]; bossRun = 0; bossPhase = 0; spinT = 0; runActive = true;
    battery = 100; msgT = 0; flash = 0; tutT = 0; coinsRun = 0; stamina = 100; paused = false; sv.runs++; g_saveDirty = 1; enterRoom();
}
static void checkBest(void) { if ((ENDLESS && room > sv.bestEndless) || (!ENDLESS && room <= LAST_ROOM && room > sv.best)) { if (ENDLESS) sv.bestEndless = room; else sv.best = room; g_saveDirty = 1; } }
static bool takeHit(void) {
    flash = 36; streak = 0; shake = 14;
    if (shields > 0) { shields--; snd(S_HIDE); setMsg("Your shield absorbed it!"); return false; }
    lives--; snd(S_HURT); setMsg("Ouch! You lost a life.");
    if (lives <= 0) { state = DEAD; sv.deaths++; checkBest(); awardStars(false); snd(S_DEATH); g_saveDirty = 1; return true; }
    return false;
}
static void resolve(bool ok) {
    if (ok) { dodged++; streak++; int gb = (luckyCoin ? 5 : 2) + (streak > 5 ? 5 : streak); addGold(gb); { char mb[64]; snprintf(mb, sizeof mb, "Survived! +%d gold  streak x%d", gb, streak); setMsg(mb); } state = PLAY; snd(S_OK); if (dodged >= 10) ach(1); }
    else if (!takeHit()) state = PLAY;
}
static void bossWin(void) {
    sv.bosses |= 1 << (bossNo() % 5); addGold(20 + 5 * (bossNo() % 5)); dodged++; ach(2); bossRun++; if (bossPhase) ach(16); g_saveDirty = 1;
    if (!ENDLESS && room >= LAST_ROOM) { state = WIN; sv.wins++; awardStars(true); snd(S_WIN); ach(8); if (diff == 2) ach(9); checkBest(); }
    else { setMsg("Boss defeated! Big gold reward!"); state = PLAY; }
}
static void bossStep(uint32_t down) {
    if (t < 60) return;
    uint32_t pr = down & (K_A | K_B | K_X | K_Y | K_UP | K_DOWN | K_LEFT | K_RIGHT); bool miss = false;
    if (pr) { if (pr & bseq[bpos]) { bpos++; btime = btimeMax; snd(S_OK);
            if (bpos >= blen) { if (bossPhase == 0) { bossPhase = 1; blen = blen + 2 > 8 ? 8 : blen + 2; for (int i = 0; i < blen; i++) bseq[i] = BK[rnd(8)]; bpos = 0; btimeMax = btimeMax * 8 / 10; if (btimeMax < 30) btimeMax = 30; btime = btimeMax; flash = 24; shake = 20; snd(S_STING); setMsg("PHASE 2! THE BOSS IS ENRAGED!"); return; } bossWin(); return; } } else miss = true; }
    else if (--btime <= 0) miss = true;
    if (miss && !takeHit()) { for (int i = 0; i < blen; i++) bseq[i] = BK[rnd(8)]; bpos = 0; btime = btimeMax; }
}
static bool solidAt(float x, float y) { int ix = (int)x, iy = (int)y; if (x < 0 || y < 0 || ix >= MW || iy >= MH) return true; return map[iy][ix] != 0; }
static bool blocked(float x, float y) { const float r = 0.22f; return solidAt(x - r, y - r) || solidAt(x + r, y - r) || solidAt(x - r, y + r) || solidAt(x + r, y + r); }
static int probe(float *dist, int *tx, int *ty) {
    float dx = cosf(pa), dy = sinf(pa), d = 0.05f;
    for (; d < 2.0f; d += 0.05f) { int ix = (int)(px_ + dx * d), iy = (int)(py_ + dy * d); if (ix < 0 || iy < 0 || ix >= MW || iy >= MH) break; if (map[iy][ix]) { *dist = d; *tx = ix; *ty = iy; return map[iy][ix]; } }
    return 0;
}
static const int cost[12] = { 10, 20, 15, 12, 18, 14, 40, 30, 25, 35, 28, 60 }, sellv[6] = { 5, 10, 7, 6, 9, 7 };
static void buy(int i) {
    if (gold < cost[i]) { setMsg("Not enough gold."); return; }
    if (i < 6) { static const int slot[6] = { 0, 1, 2, 3, 4, 5 }; inv[slot[i]]++; }
    else if (i == 6) { if (lantern) { setMsg("You already own that."); return; } lantern = true; }
    else if (i == 7) { if (hourglass) { setMsg("You already own that."); return; } hourglass = true; }
    else if (i == 8) { if (luckyCoin) { setMsg("You already own that."); return; } luckyCoin = true; }
    else if (i == 9) { if (boots) { setMsg("You already own that."); return; } boots = true; }
    else if (i == 10) { if (magnet) { setMsg("You already own that."); return; } magnet = true; }
    else { if (maxLives >= 6) { setMsg("Max health reached."); return; } maxLives++; lives++; }
    gold -= cost[i]; snd(S_BUY); setMsg("Purchased!"); ach(3);
}
static void sellItem(int i) { if (inv[i] <= 0) { setMsg("You have none to sell."); return; } inv[i]--; gold += sellv[i]; setMsg("Sold!"); }
static void useItem(int i) {
    if (i == 0) { if (inv[0] > 0 && lives < maxLives) { inv[0]--; lives++; setMsg("Bandage used. +1 life"); } else setMsg(inv[0] > 0 ? "Already at full health." : "No bandages."); }
    else if (i == 3) { if (inv[3] > 0 && battery < 100) { inv[3]--; battery = battery + 60 > 100 ? 100 : battery + 60; setMsg("Battery inserted."); } else setMsg(inv[3] > 0 ? "Battery is full." : "No batteries."); }
    else if (i == 4) { if (inv[4] > 0) { inv[4]--; speedT = 600; setMsg("Speed boost! Sprint freely."); } else setMsg("No speed potions."); }
    else if (i == 5) { if (inv[5] > 0) { inv[5]--; candleT = 1800; setMsg("The candle lights your way."); } else setMsg("No candles."); }
    else setMsg("That one is used automatically.");
}
static void lootCrate(int x, int y) {
    looted[y][x] = true; int r = rnd(100), g = 0;
    if (r < 45) { g = 3 + rnd(7); setMsg("You find gold in the crate!"); } else if (r < 58) { inv[3]++; setMsg("Found a battery!"); } else if (r < 68) { bandages++; setMsg("Found a bandage!"); }
    else if (r < 76) { inv[5]++; setMsg("Found a candle!"); } else if (r < 82) { inv[4]++; setMsg("Found a speed potion!"); } else if (r < 86) { shields++; setMsg("Found a shield!"); }
    else if (r < 90) { g = 12 + rnd(10); setMsg("Hidden treasure!"); } else setMsg("Just dust and splinters.");
    if (g) { if (luckyCoin) g = g * 3 / 2; addGold(g); }
}
static bool losTo(float x, float y) { float dx = x - px_, dy = y - py_, dd = hypotf(dx, dy) + 1e-4f; int n = (int)(dd / .15f); for (int q = 1; q < n; q++) if (solidAt(px_ + dx * q / n, py_ + dy * q / n)) return false; return true; }
static float adiff(float a, float b) { float d = a - b; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; return d; }
// ---------------------------------------------------------------- update// ---------------------------------------------------------------- update
static void doMove(const Input *in) {
    float f = 0, tr = 0, cx = in->cx / 156.f, cy = in->cy / 156.f;
    if (in->held & K_UP) f += 1; if (in->held & K_DOWN) f -= 1; if (in->held & K_LEFT) tr -= 1; if (in->held & K_RIGHT) tr += 1;
    if (fabsf(cx) < .15f) cx = 0; if (fabsf(cy) < .15f) cy = 0;
    f += cy; tr += cx; if (f > 1) f = 1; if (f < -1) f = -1; if (tr > 1) tr = 1; if (tr < -1) tr = -1;
    bool sprint = (in->held & K_B) && f > 0 && (stamina > 4 || speedT > 0) && !(state == EVENT && (ev == EV_BOSS || ev == EV_WHISPER)); if (sprint) { if (speedT == 0) stamina -= (boots ? .45f : .9f) * (1.f - .2f * sv.upg[1]); } else if (stamina < 100) stamina += .4f;
    pa += tr * (sv.turn == 0 ? .035f : (sv.turn == 2 ? .07f : .05f)); float sp = (sprint ? (speedT > 0 ? .14f : .115f) : (speedT > 0 ? .085f : .07f)) * f, nx = px_ + cosf(pa) * sp, ny = py_ + sinf(pa) * sp;
    if (!blocked(nx, py_)) px_ = nx; if (!blocked(px_, ny)) py_ = ny;
    moving = fabsf(f) > .1f; usedInput = moving || fabsf(tr) > .1f; if (moving) { bobPh += sprint ? 0.3f : 0.2f; stepAcc += sprint ? 1.7f : 1.f; if (stepAcc > 22.f) { stepAcc = 0; snd(S_FOOT); } }
}
void game_update(const Input *in) {
    fr++; uint32_t down = in->down, held = in->held;
    if (paused) { if (down & K_X) { sv.soundOff ^= 1; g_saveDirty = 1; } if (down & K_Y) { sv.turn = (sv.turn + 1) % 3; g_saveDirty = 1; }
        if (down & (K_START | K_A)) paused = false; else if (down & K_B) { paused = false; awardStars(false); state = TITLE; hiding = false; g_saveDirty = 1; } return; }
    if ((state == PLAY || state == EVENT) && (down & K_START)) { paused = true; return; }
    if (state == TITLE && (down & K_START)) g_quit = 1;
    if (state == PLAY && room == 1) tutT++;
    bool inGame = (state == PLAY || state == EVENT);
    if (msgT > 0) msgT--; if (achT > 0) achT--; if (hideCool > 0) hideCool--; if (fade > 0) fade -= 0.03f; if (flash > 0) flash--;
    if (inGame && gold >= 100) ach(6);
    if (candleT > 0) candleT--; if (speedT > 0) speedT--;
    light = (dark || (state == EVENT && ev == EV_DIM)) && inGame && (candleT > 0 || ((held & K_SELECT) && battery > 0));
    ducking = state == EVENT && ev == EV_SWARM && (held & K_DOWN);
    if ((down & K_SELECT) && inGame && (dark || (state == EVENT && ev == EV_DIM))) snd(S_CLICK);
    if (shake > 0) shake--; if ((state == PLAY || state == EVENT) && lives == 1 && maxLives > 1 && fr % 55 == 0) snd(S_HEART);
    if (spinT > 0) { spinT--; if (spinT % 5 == 0) { for (int i = 0; i < 3; i++) reel[i] = spinT > 10 * (i + 1) ? rnd(5) : reelF[i]; snd(S_TICK); }
        if (spinT == 0) { int pay = 0; if (reelF[0] == reelF[1] && reelF[1] == reelF[2]) { pay = betSel * 15; ach(15); } else if (reelF[0] == reelF[1] || reelF[1] == reelF[2] || reelF[0] == reelF[2]) pay = betSel * 3;
            if (pay > 0) { gold += pay; snd(S_BUY); char mb[48]; snprintf(mb, sizeof mb, "You win %d gold!", pay); setMsg(mb); } else setMsg("No luck. Try again!"); } }
    if (light) { if (candleT == 0 && fr % (2 + sv.upg[5]) == 0) battery--; } else if (battery < 100 && fr % 6 == 0) battery++;
    eyesClosed = state == EVENT && (ev == EV_GLARE || ev == EV_DEVOUR) && (held & K_L);
    // station (touch UI) in 3D space
    bool nearSt = inGame && stKind > 0 && !hiding && hypotf(px_ - (stx + .5f), py_ - (sty + .5f)) < 2.3f;
    if (nearSt && (down & K_TOUCH) && !(state == EVENT && (ev == EV_FLOOD || ev == EV_BOSS))) {
        int tx = in->tx, ty = in->ty;
        if (stKind == 1) for (int i = 0; i < 3; i++) { int x = 15 + i * 100; if (tx >= x && tx < x + 90 && ty >= 120 && ty < 190) {
            if (lockType == 0) { if (!opened[i]) { opened[i] = true; if (drawer[i] == 1) { hasKey = true; setMsg("Found the key! Open the door."); stKind = 0; } else if (drawer[i] == 2) { addGold(1 + rnd(5)); setMsg("Found some gold."); } else setMsg("Empty."); } }
            else { cur[i] = !cur[i]; if (cur[0] == pat[0] && cur[1] == pat[1] && cur[2] == pat[2]) { hasKey = true; stKind = 0; setMsg("Click! The lock opens."); ach(12); } } } }
        else if (stKind == 3 && !chestOpen && tx >= 110 && tx < 210 && ty >= 120 && ty < 180) { chestOpen = true; addGold(3 + rnd(10)); setMsg("The chest holds gold!"); ach(13); }
        else if (stKind == 4 && !fountainUsed && tx >= 110 && tx < 210 && ty >= 120 && ty < 180) { fountainUsed = true; ach(11); if (lives < maxLives) { lives++; setMsg("The water restores you. +1 life"); } else { addGold(3); setMsg("Coins in the water. +3 gold"); } }
        else if (stKind == 5) { for (int i = 0; i < 3; i++) { int x = 20 + i * 95; if (tx >= x && tx < x + 85 && ty >= 150 && ty < 172) betSel = i == 0 ? 10 : (i == 1 ? 25 : 50); }
            if (tx >= 110 && tx < 210 && ty >= 180 && ty < 210 && spinT == 0) { if (gold >= betSel) { gold -= betSel; spinT = 45; for (int i = 0; i < 3; i++) reelF[i] = rnd(5); snd(S_CLICK); } else setMsg("Not enough gold."); } }
        else if (stKind == 2) { for (int i = 0; i < 3; i++) if (tx >= 8 + i * 104 && tx < 106 + i * 104 && ty >= 60 && ty < 76) shopPage = i;
            for (int i = 0; i < 6; i++) { int x = 15 + (i % 2) * 160, y = 80 + (i / 2) * 38; if (tx >= x && tx < x + 145 && ty >= y && ty < y + 34) { if (shopPage == 2) sellItem(i); else buy(shopPage * 6 + i); } } }
    } else if (inGame && !nearSt && (down & K_TOUCH) && in->tx >= 96 && in->ty >= 60 && in->ty < 180) useItem((in->ty - 60) / 20);
    switch (state) {
        case TITLE:
            pa = -PI / 2 + 0.35f * sinf(fr * 0.012f); bobPh += 0.04f;
            if (down & K_LEFT) diff = diff > 0 ? diff - 1 : 0; if (down & K_RIGHT) diff = diff < 3 ? diff + 1 : 3;
            if (down & K_X) { state = BESTIARY; sel = 0; } if (down & K_Y) state = ACHS; if (down & K_R) state = UPGR; if (down & K_A) newGame(); break;
        case UPGR: { if (down & K_B) state = TITLE;
            if (down & K_TOUCH) { int tx = in->tx, ty = in->ty; for (int i = 0; i < NUPG; i++) { int y = 26 + i * 24; if (tx >= 8 && tx < 312 && ty >= y && ty < y + 22) { int lv = sv.upg[i]; if (lv >= UPMAX[i]) setMsg("Already maxed."); else if (sv.stars < UPCOST[i][lv]) setMsg("Not enough stars."); else { sv.stars -= UPCOST[i][lv]; sv.upg[i]++; setMsg("Upgrade purchased!"); ach(17); snd(S_BUY); g_saveDirty = 1; } } }
                for (int k = 0; k < 3; k++) if (tx >= 8 + k * 104 && tx < 106 + k * 104 && ty >= 190 && ty < 212) { sv.mods ^= 1 << k; g_saveDirty = 1; snd(S_CLICK); } } break; }
        case BESTIARY: if (down & K_LEFT) sel = sel > 0 ? sel - 1 : NENT - 1; if (down & K_RIGHT) sel = sel < NENT - 1 ? sel + 1 : 0; if (down & K_B) state = TITLE; break;
        case ACHS: if (down & K_B) state = TITLE; break;
        case CARD: if (++t >= 150 || (down & K_A)) { state = afterCard; t = 0; } break;
        case OPENING: doorOpen = ++t / 30.f; if (t >= 30) { room++; if (!ENDLESS && room > LAST_ROOM) { state = WIN; checkBest(); awardStars(true); snd(S_WIN); } else { enterRoom(); checkBest(); } } break;
        case PLAY: case EVENT: {
            if (!hiding && !(state == EVENT && ev == EV_BOSS)) doMove(in); else { moving = false; usedInput = false; }
            for (int i = 0; i < npk; i++) if (pk[i].on && hypotf(px_ - pk[i].x, py_ - pk[i].y) < (magnet ? 1.6f : .6f)) { pk[i].on = false; int g = 0;
                if (pk[i].type == 0) { g = 1 + rnd(2); coinsRun++; } else if (pk[i].type == 2) { g = 5 + rnd(4); setMsg("A gem! Nice."); } else if (pk[i].type == 3) { g = 10 + rnd(6); setMsg("A gold bar!"); } else { bandages++; setMsg("Found a bandage!"); }
                if (g) { if (luckyCoin) g = g * 3 / 2; addGold(g); } if (coinsRun >= 25) ach(14); }
            if (state == PLAY && (down & K_Y)) useItem(0);
            if (state == PLAY && (down & K_X)) useItem(4);
            bool hideOK = state == PLAY || ev == EV_LURKER || ev == EV_MIMIC || ev == EV_DEVOUR;
            if ((down & K_A) && hideCool == 0) {
                float d; int tx, ty; int tile = probe(&d, &tx, &ty);
                if (hiding) { hiding = false; hideCool = 15; snd(S_HIDE); }
                else if (tile == 3 && d < 1.6f && hideOK) { hiding = true; hideCool = 15; snd(S_HIDE); }
                else if (state == PLAY && tile == 2 && d < 1.6f && !looted[ty][tx]) lootCrate(tx, ty);
                else if (state == PLAY && tile == 5 && d < 1.7f) {
                    if (locked && !hasKey && skeletons > 0) { skeletons--; hasKey = true; stKind = 0; setMsg("Skeleton key used!"); ach(4); }
                    if (locked && !hasKey) setMsg(lockType == 0 ? "Locked! Search the cabinet." : "Locked! Match the lights.");
                    else { state = OPENING; t = 0; hideCool = 15; snd(S_DOOR); }
                }
            }
            if (state == PLAY && pendingEvent && hypotf(px_ - (startX + .5f), py_ - (startY + .5f)) > 4.5f) { bfs((int)px_, (int)py_); int nb = 999; for (int i = 0; i < nclosets; i++) { int dd = bdist[closets[i][3]][closets[i][2]]; if (dd >= 0 && dd < nb) nb = dd; } if (nb <= 9) { pendingEvent = false; startEvent(); } }
            if (state == EVENT) {
                int b = bonus(); t++;
                switch (ev) {
                    case EV_LURKER: if (t > warnLen && t % 20 == 0) snd(S_HEART); if (t == warnLen) buildChase(doorX + .5f, 1.5f, px_, py_); if (t == warnLen + 90) resolve(hiding); break;
                    case EV_GLARE: if (t == 210 + b) resolve(eyesClosed); break;
                    case EV_SNARE: { uint32_t pr = down & (K_X | K_Y | K_R | K_UP | K_DOWN | K_LEFT | K_RIGHT); if (t >= 60 && pr) resolve((pr & snareKey) != 0); else if (t >= 150 + b) resolve(false); break; }
                    case EV_WHISPER: { uint32_t any = down & (K_A | K_B | K_X | K_Y | K_L | K_R | K_UP | K_DOWN | K_LEFT | K_RIGHT); if (t >= 40 && (any || usedInput)) resolve(false); else if (t >= 180 + b) resolve(true); break; }
                    case EV_SKITTER: if (t == 20) buildChase(doorX + .5f, 1.5f, px_, py_); if (t >= 20 && (down & K_A)) mash++; if (mash >= 12) resolve(true); else if (t >= 170 + b) resolve(false); break;
                    case EV_MIMIC: if (t == 200) resolve(!hiding); break;
                    case EV_FLOOD: if (down & K_TOUCH) taps++; if (taps >= 10) resolve(true); else if (t >= 200 + b) resolve(false); break;
                    case EV_DEVOUR: if (t == 240 + b) resolve(hiding && (held & K_L)); break;
                    case EV_PENDULUM: if (t >= 30 && (down & K_A)) { int ps = pendPos(t); resolve(ps >= 70 && ps <= 130); } else if (t >= 210 + b) resolve(false); break;
                    case EV_GALE: if (t == 150 + b / 2) { uint32_t o = galeKey == K_LEFT ? K_RIGHT : K_LEFT; resolve((held & galeKey) && !(held & o)); } break;
                    case EV_STILL: { float dxs = stillX - px_, dys = stillY - py_, dist = hypotf(dxs, dys) + 1e-4f; bool los = true; int st2 = (int)(dist / .15f); for (int q = 1; q < st2; q++) if (solidAt(px_ + dxs * q / st2, py_ + dys * q / st2)) { los = false; break; }
                        bool seen = los && fabsf(adiff(atan2f(dys, dxs), pa)) < .6f;
                        if (!seen) { bfs((int)px_, (int)py_); int cx = (int)stillX, cy = (int)stillY; float tx = px_, ty = py_;
                            if (cx >= 0 && cy >= 0 && cx < RW && cy < RH && bdist[cy][cx] > 0) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int bd = bdist[cy][cx], bx = cx, by = cy; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] >= 0 && bdist[ny][nx] < bd) { bd = bdist[ny][nx]; bx = nx; by = ny; } } tx = bx + .5f; ty = by + .5f; }
                            float ddx = tx - stillX, ddy = ty - stillY, dd = hypotf(ddx, ddy) + 1e-4f; stillX += ddx / dd * .05f; stillY += ddy / dd * .05f; }
                        if (dist < 1.1f && los) resolve(false); else if (t >= 300 + b) resolve(true); break; }
                    case EV_DIM: if (t == 40) buildChase(doorX + .5f, 1.5f, px_, py_); if (light && t >= 40) litFrames++; if (t == 220 + b) resolve(litFrames >= 45); break;
                    case EV_CHOIR: { if (t >= 30) { bfs((int)chX, (int)chY); int cx = (int)px_, cy = (int)py_; if (cx >= 0 && cy >= 0 && cx < RW && cy < RH && bdist[cy][cx] > 0) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int bd = bdist[cy][cx], bx = cx, by = cy;
                            for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] >= 0 && bdist[ny][nx] < bd) { bd = bdist[ny][nx]; bx = nx; by = ny; } }
                            float ddx = bx + .5f - px_, ddy = by + .5f - py_, dd = hypotf(ddx, ddy) + 1e-4f, nx2 = px_ + ddx / dd * .032f, ny2 = py_ + ddy / dd * .032f; if (!blocked(nx2, py_)) px_ = nx2; if (!blocked(px_, ny2)) py_ = ny2; } }
                        float dist = hypotf(chX - px_, chY - py_); if (dist < 1.3f && losTo(chX, chY)) resolve(false); else if (t >= 260 + b) { bfs((int)chX, (int)chY); int dd2 = bdist[(int)py_][(int)px_], mx = 0; for (int yy = 0; yy < RH; yy++) for (int xx = 0; xx < RW; xx++) if (bdist[yy][xx] > mx) mx = bdist[yy][xx]; int need = mx - 1 < 6 ? mx - 1 : 6; resolve(dd2 >= need || dd2 < 0); } break; }
                    case EV_BURROW: if (t == 50) { burX = px_; burY = py_; } if (t == 230 + b / 2) resolve(hypotf(px_ - burX, py_ - burY) > 2.3f); break;
                    case EV_METRO: { if (t >= 60 && t <= 180 && (t - 60) % 40 == 0) snd(S_TICK); int bt = 60 + 40 * beatIdx, tol = 9 + b / 6; if (down & K_A) { if (abs(t - bt) <= tol) { beatIdx++; if (beatIdx >= 4) resolve(true); } else resolve(false); } else if (t > bt + tol) resolve(false); break; }
                    case EV_SWARM: if (t == 150 + b / 2) resolve((held & K_DOWN) != 0); break;
                    case EV_LEECH: { int d2 = (down & K_LEFT) ? 0 : ((down & K_RIGHT) ? 1 : -1); if (t >= 20 && d2 >= 0 && d2 != leechLast) { leechLast = d2; leechCount++; } if (leechCount >= 10) resolve(true); else if (t >= 200 + b) resolve(false); break; }
                    case EV_PUPPET: { int t0 = 40 + puppetLen * 28; uint32_t dp = down & (K_UP | K_DOWN | K_LEFT | K_RIGHT); if (t >= t0 && dp) { if (dp & puppetSeq[puppetPos]) { puppetPos++; if (puppetPos >= puppetLen) resolve(true); } else resolve(false); } else if (t >= t0 + 150 + b) resolve(false); break; }
                    case EV_TOLL: { for (int k = 0; k < 3; k++) if (t == 70 + 60 * k) snd(S_BELL); bool frz = false; for (int k = 0; k < 3; k++) if (t >= 70 + 60 * k && t <= 98 + 60 * k) frz = true; uint32_t any = down & (K_A | K_B | K_X | K_Y | K_L | K_R | K_UP | K_DOWN | K_LEFT | K_RIGHT); if (frz && (any || usedInput)) resolve(false); else if (t >= 250) resolve(true); break; }
                    case EV_ANGLER: { float dxs = chX - px_, dys = chY - py_, dd = hypotf(dxs, dys) + 1e-4f; bool los = true; int n2 = (int)(dd / .15f); for (int q = 1; q < n2; q++) if (solidAt(px_ + dxs * q / n2, py_ + dys * q / n2)) { los = false; break; }
                        bool seen = los && fabsf(adiff(atan2f(dys, dxs), pa)) < .7f; if (t >= 30 && seen) stare++; if (stare > 24) resolve(false); else if (t >= 220 + b) resolve(true); break; }
                    case EV_BOSS: bossStep(down); break;
                }
            }
            break; }
        case DEAD: case WIN: if (down & K_A) state = TITLE; break;
    }
}

// ---------------------------------------------------------------- 3D rendering
static float zx[400]; static float ambK, fogK;
#include "models.inc"
#include "sounds.inc"
static bool shape(int type, float u, float v, int *r, int *g, int *b) {
    float x = u - .5f;
    switch (type) {
        case 1: { float y = v - .55f; if (x * x / .1764f + y * y / .2304f < 1) { float s = 1 - v * .5f; *r = (int)(34 * s); *g = (int)(8 * s); *b = (int)(52 * s);
            float ex = fabsf(x) - .17f, ey = v - .3f; if (ex * ex / .0064f + ey * ey / .0036f < 1) *r = *g = *b = 255;
            if (v > .5f && v < .66f && fabsf(x) < .25f) *r = *g = *b = sinf(u * 50) > 0 ? 235 : 10; return true; } return false; }
        case 2: { float y = v - .62f; if (x * x / .09f + y * y / .029f < 1) { *r = 52; *g = 30; *b = 22; float ex = fabsf(x) - .08f, ey = v - .58f; if (ex * ex + ey * ey < .0016f || (x * x + (v - .52f) * (v - .52f)) < .0009f) { *r = 255; *g = 30; *b = 30; } return true; }
            if (v > .55f && v < .96f - fabsf(x) * .5f && fabsf(fmodf(u * 8, 1) - .5f) < .09f) { *r = 28; *g = 16; *b = 12; return true; } return false; }
        case 3: { float y = v - .2f; if (x * x / .0289f + y * y / .0225f < 1) { *r = 205; *g = 212; *b = 235; float ex = fabsf(x) - .08f, ey = v - .2f; if (ex * ex / .0025f + ey * ey / .0064f < 1) *r = *g = *b = 5; return true; }
            if (v > .32f) { float hw = .1f + .38f * (v - .32f) / .68f; if (fabsf(x) < hw) { float s = 1 - v * .6f; *r = (int)(46 * s); *g = (int)(48 * s); *b = (int)(78 * s); return true; } } return false; }
        case 6: { float sq = .25f + .75f * fabsf(cosf(fr * .07f)), dx = x / (.5f * sq), dy = (v - .5f) / .5f, q = dx * dx + dy * dy; if (q < 1) { *r = 255; *g = 210; *b = 60; if (q > .6f) { *r = 200; *g = 150; *b = 30; } if (dx < -.3f && dy < -.2f) { *r = 255; *g = 250; *b = 200; } return true; } return false; }
        case 7: { float dy = v - .5f; if (fabsf(x) < .45f && fabsf(dy) < .35f) { *r = *g = *b = 235; if ((fabsf(x) < .1f && fabsf(dy) < .28f) || (fabsf(x) < .3f && fabsf(dy) < .08f)) { *r = 220; *g = 30; *b = 40; } return true; } return false; }
        case 4: { float y = v - .5f; if (x * x / .25f + y * y / .1f < 1) { *r = 238; *g = 238; *b = 240; float d2 = x * x + y * y; if (d2 < .03f) { *r = 190; *g = 20; *b = 20; } if (d2 < .0045f) *r = *g = *b = 4; if (v < .3f) { *r = *r * 3 / 4; *g = *g * 3 / 4; *b = *b * 3 / 4; } return true; } return false; }
        case 5: { float y = v - .62f; if (x * x / .2f + y * y / .2f < 1) { float s = 1 - v * .45f; *r = (int)(80 * s) + bossNo() % 5 * 18; *g = (int)(10 * s); *b = (int)(30 * s) + bossNo() % 5 * 22;
            float ex = fabsf(x) - .14f, ey = v - .45f; if (ex * ex / .006f + ey * ey / .004f < 1) { *r = 255; *g = 240; *b = 120; }
            int bq = bossNo() % 5; if (bq == 1) { float q2 = (fabsf(x) - .14f) * (fabsf(x) - .14f) + (v - .45f) * (v - .45f); if (q2 > .0036f && q2 < .0081f) *r = *g = *b = 240; } if (bq == 3 && v > .85f) { *r = 40; *g = 90; *b = 200; } if (bq == 4 && nz((int)(u * 60), (int)(v * 60), 2) > 245) *r = *g = *b = 255; if (v > .62f && v < .7f && fabsf(x) < .22f) *r = *g = *b = 0; return true; }
            float h = .26f * (1 - fabsf(fmodf(u * 5, 1) * 2 - 1)); if (v > .3f - h && v < .3f && fabsf(x) < .36f) { *r = 220; *g = 180; *b = 60; return true; } return false; }
    }
    return false;
}
static float rayDist(float ang) { float dx = cosf(ang), dy = sinf(ang); for (float d = .1f; d < 20.f; d += .1f) if (solidAt(px_ + dx * d, py_ + dy * d)) return d; return 20.f; }
static void render_world(void) {
    float dx = cosf(pa), dy = sinf(pa), plx = -dy * .66f, ply = dx * .66f; int f = floorOf(room), hor = 120 + (int)(sinf(bobPh) * 3) + (shake > 0 ? (int)(sinf(fr * 2.3f) * shake * .4f) : 0);
    static uint8_t rowc[240][3]; static float rowd[240];
    for (int y = 0; y < 240; y++) { float d = y < hor ? 120.f / (hor - y + .5f) : 120.f / (y - hor + .5f); float s = ambK / (1 + d * d * fogK); if (s > 1) s = 1; const int *c = y < hor ? CEC[f] : FLC[f];
        rowd[y] = d; float yv = 1 - 0.25f * fabsf((y - 120) / 120.f); s *= yv; rowc[y][0] = (uint8_t)c8((int)(c[0] * s * 1.5f * tintP[0] / 100.f)); rowc[y][1] = (uint8_t)c8((int)(c[1] * s * 1.5f * tintP[1] / 100.f)); rowc[y][2] = (uint8_t)c8((int)(c[2] * s * 1.5f * tintP[2] / 100.f)); }
    const int RAYW = quality ? 4 : 2, NR = 400 / RAYW;
    for (int rx = 0; rx < NR; rx++) {
        float cam = 2.f * rx / NR - 1.f, rdx = dx + plx * cam, rdy = dy + ply * cam; int mx = (int)px_, my = (int)py_;
        float ddx = fabsf(rdx) < 1e-6f ? 1e30f : fabsf(1.f / rdx), ddy = fabsf(rdy) < 1e-6f ? 1e30f : fabsf(1.f / rdy), sdx, sdy; int sx, sy, side = 0, tile = 1;
        if (rdx < 0) { sx = -1; sdx = (px_ - mx) * ddx; } else { sx = 1; sdx = (mx + 1.f - px_) * ddx; }
        if (rdy < 0) { sy = -1; sdy = (py_ - my) * ddy; } else { sy = 1; sdy = (my + 1.f - py_) * ddy; }
        for (int i = 0; i < 40; i++) { if (sdx < sdy) { sdx += ddx; mx += sx; side = 0; } else { sdy += ddy; my += sy; side = 1; } if (mx < 0 || my < 0 || mx >= MW || my >= MH) { tile = 1; break; } tile = map[my][mx]; if (tile) break; }
        float perp = side == 0 ? sdx - ddx : sdy - ddy; if (perp < .05f) perp = .05f; for (int k = 0; k < RAYW; k++) zx[rx * RAYW + k] = perp;
        int lineH = (int)(240.f / perp), ds = hor - lineH / 2, de = hor + lineH / 2; float wx = side == 0 ? py_ + perp * rdy : px_ + perp * rdx; wx -= floorf(wx); int tx = (int)(wx * 64); if ((side == 0 && rdx > 0) || (side == 1 && rdy < 0)) tx = 63 - tx;
        int ti = tile == 1 ? (wallVar ? 13 + f : f) : (tile == 5 ? 5 : (tile == 3 ? 6 : (tile == 4 ? 7 : FURN[f])));
        float sh = ambK / (1 + perp * perp * fogK); if (side) sh *= .8f; if (tile == 2 && looted[my][mx]) sh *= .6f; sh *= 1.f - .35f * cam * cam; int shi = (int)(sh * 256); if (shi > 256) shi = 256; int shiR = shi * tintP[0] / 100, shiG = shi * tintP[1] / 100, shiB = shi * tintP[2] / 100;
        float tstep = 64.f / lineH, tpos = ds < 0 ? -ds * tstep : 0; int colf = (int)(256 * (1 - .35f * cam * cam));
        {
            uint8_t *col = FB + (rx * RAYW) * 240 * 3; float tp = tpos;
            for (int y = 0; y < 240; y++) { uint8_t *p = col + (239 - y) * 3;
                if (y >= ds && y < de) { int tv = (int)tp; tp += tstep; if (tv > 63) tv = 63; if (tile == 5) tv += (int)(doorOpen * 64); int r, g, b;
                    if (tv > 63) { r = g = b = 0; } else { const uint8_t *tc = &TEX[ti][(tv * 64 + tx) * 3]; r = (tc[0] * shiR) >> 8; g = (tc[1] * shiG) >> 8; b = (tc[2] * shiB) >> 8;
                        if (tile == 1 && quality < 2 && ((mx * 7 + my * 3) & 3) == 0) { int ddx2 = tx - 32, ddy2 = tv - 22, d2 = ddx2 * ddx2 + ddy2 * ddy2; float lk = ambK * 1.4f; if (lk > 1.f) lk = 1.f;
                            if (d2 < 10) { r = (int)(255 * lk); g = (int)(214 * lk); b = (int)(140 * lk); } else if (d2 < 120) { int a = (int)((120 - d2) * 1.0f * lk); r += a; g += a * 3 / 4; b += a / 2; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; } }
                        if (tile == 5 && tx > 25 && tx < 39 && tv > 4 && tv < 12) { if (locked && !hasKey) { r = 230; g = 30; b = 30; } else { r = 40; g = 220; b = 70; } }
                        if (tile == 4 && mx == stx && my == sty && tx > 24 && tx < 40 && tv > 0 && tv < 5) { static const int SC[6][3] = { {0,0,0}, {240,40,40}, {250,200,60}, {250,140,40}, {60,160,255}, {200,90,255} }; r = SC[stKind][0]; g = SC[stKind][1]; b = SC[stKind][2]; }
                        if (tile == 3 && ev == EV_MIMIC && state == EVENT && t > 100 && tv > 10 && tv < 15 && ((tx > 18 && tx < 25) || (tx > 38 && tx < 45))) { r = 255; g = 20; b = 20; } }
                    p[0] = (uint8_t)b; p[1] = (uint8_t)g; p[2] = (uint8_t)r; }
                else { int fr_ = rowc[y][0], fg_ = rowc[y][1], fb_ = rowc[y][2]; float fx = px_ + rowd[y] * rdx, fy = py_ + rowd[y] * rdy;
                    if (quality >= 2) { } else if (y >= hor) { int ix_ = (int)fx, iy_ = (int)fy; bool onp = fx >= 0 && fy >= 0 && ix_ < RW && iy_ < RH && pm[iy_][ix_]; float cdx = onp ? 0.f : 9.f;
                        if (cdx < .8f) { fr_ = fr_ * 2; fg_ = fg_ * 2 / 5; fb_ = fb_ * 1 / 2; { float ex = fx - ix_, ey = fy - iy_, m = ex; int nxn = ix_ - 1, nyn = iy_; if (1 - ex < m) { m = 1 - ex; nxn = ix_ + 1; nyn = iy_; } if (ey < m) { m = ey; nxn = ix_; nyn = iy_ - 1; } if (1 - ey < m) { m = 1 - ey; nxn = ix_; nyn = iy_ + 1; }
                          if (m < .09f && !(nxn >= 0 && nyn >= 0 && nxn < RW && nyn < RH && pm[nyn][nxn])) { fr_ = fr_ * 3 / 2; fg_ = fg_ * 3; fb_ = fb_ * 2 / 3; } } }
                        else if ((((int)(fx * 2.f)) + ((int)(fy * 2.f))) & 1) { fr_ = fr_ * 7 / 10; fg_ = fg_ * 7 / 10; fb_ = fb_ * 7 / 10; } }
                    else if (fy - 3.f * (int)(fy * .3333f) < .35f) { fr_ = fr_ * 5 / 10; fg_ = fg_ * 5 / 10; fb_ = fb_ * 5 / 10; }
                    if (quality < 2) { int bi = (int)(fy * 16.f); if (bi < 0) bi = 0; if (bi > 287) bi = 287; int bd = BAND[bi]; fr_ = fr_ * bd >> 8; fg_ = fg_ * bd >> 8; fb_ = fb_ * bd >> 8; }
                    if (fr_ > 255) fr_ = 255; if (fg_ > 255) fg_ = 255; if (fb_ > 255) fb_ = 255;
                    p[0] = (uint8_t)((fb_ * colf) >> 8); p[1] = (uint8_t)((fg_ * colf) >> 8); p[2] = (uint8_t)((fr_ * colf) >> 8); } }
        }
        for (int k = 1; k < RAYW; k++) memcpy(FB + (rx * RAYW + k) * 720, FB + (rx * RAYW) * 720, 720);   // columns of one ray are identical
    }
    ntr = 0; Mbr = 1.f; triBudget = quality >= 2 ? 450 : (quality == 1 ? 800 : MAXTRI); float camz = ducking ? .3f : .5f;
    if (state == TITLE && (fr / 220) % 3 == 2 && fr % 220 < 60) { setM(doorX + .5f, 3.2f, 0, PI / 2, .42f); Mbr = 5.f; mLurker(fr * .2f); }
    if (state == EVENT) {
        float yawp, fdx = cosf(pa), fdy = sinf(pa);
        if (ev == EV_LURKER && t >= warnLen && chaseN > 1) { float x, y; chaseAt((t - warnLen) / 90.f, &x, &y); yawp = atan2f(py_ - y, px_ - x); setM(x, y, 0, yawp, .42f); Mbr = 5.f; mLurker(fr * .3f); }
        if (ev == EV_SKITTER && t >= 20 && chaseN > 1) { float x, y; chaseAt((t - 20) / 150.f, &x, &y); yawp = atan2f(py_ - y, px_ - x); setM(x, y, 0, yawp, .5f); Mbr = 3.5f; mSkitter(fr * .5f); }
        if (ev == EV_DIM && t >= 40 && chaseN > 1) { float x, y; chaseAt((t - 40) / 180.f, &x, &y); yawp = atan2f(py_ - y, px_ - x); setM(x, y, 0, yawp, .45f); Mbr = 4.f; mDimmer(fr * .2f); }
        if (ev == EV_CHOIR) for (int k = 0; k < 3; k++) { float a2 = fr * .02f + k * 2.094f, x = chX + cosf(a2) * .6f, y = chY + sinf(a2) * .6f; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .12f + .05f * sinf(fr * .06f + k), yawp, .4f); Mbr = 2.6f; mChoir(fr * .1f + k); }
        if (ev == EV_BURROW) { if (burX > -50) { setM(burX, burY, .01f, 0, 1.f); Mbr = 1.f; P_box(0, 0, 0, .75f, .75f, .004f, 18, 8, 8, 0); for (int k = 0; k < 6; k++) P_box(cosf(k * 1.05f) * .6f, sinf(k * 1.05f) * .6f, .006f, .35f, .02f, .004f, 10, 4, 4, 0); }
            if (t >= 200 && burX > -50) { float hg = (t - 200) / 30.f; if (hg > 1) hg = 1; setM(burX, burY, 0, 0, .55f); Mbr = 3.f; mBurrower(hg, fr * .2f); } }
        if (ev == EV_LEECH) { float bd = rayDist(pa) - .5f; if (bd > 2.f) bd = 2.f; if (bd < 1.f) bd = 1.f; float x = px_ + fdx * bd, y = py_ + fdy * bd; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .02f, yawp, .5f); Mbr = 3.f; mLeech(fr * .3f, 1.f - leechCount * .08f); }
        if (ev == EV_PUPPET && t >= 20) { float bd = rayDist(pa) - .6f; if (bd > 4.f) bd = 4.f; if (bd < 1.8f) bd = 1.8f; float x = px_ + fdx * bd, y = py_ + fdy * bd; int t0 = 40 + puppetLen * 28, di = -1; yawp = atan2f(py_ - y, px_ - x);
            if (t >= 30 && t < t0 && (t - 30) % 28 < 22) { uint32_t k2 = puppetSeq[(t - 30) / 28]; di = k2 == K_UP ? 0 : (k2 == K_DOWN ? 1 : (k2 == K_LEFT ? 2 : 3)); } setM(x, y, 0, yawp, .42f); Mbr = 3.f; mPuppet(fr * .1f, di); }
        if (ev == EV_TOLL) { float bd = rayDist(pa) - .6f; if (bd > 4.f) bd = 4.f; if (bd < 1.8f) bd = 1.8f; float x = px_ + fdx * bd, y = py_ + fdy * bd; yawp = atan2f(py_ - y, px_ - x); setM(x, y, 0, yawp, .5f); Mbr = 3.f; mBell(sinf(3.14159f * t / 30.f) * .5f); }
        if (ev == EV_ANGLER && t >= 20) { yawp = atan2f(py_ - chY, px_ - chX); setM(chX, chY, .6f + .08f * sinf(fr * .08f), yawp, .55f); Mbr = 2.5f; mAngler(fr * .15f); }
        if (ev == EV_METRO) { float bd = rayDist(pa) - .6f; if (bd > 3.4f) bd = 3.4f; if (bd < 1.6f) bd = 1.6f; float x = px_ + fdx * bd, y = py_ + fdy * bd; yawp = atan2f(py_ - y, px_ - x); setM(x, y, 0, yawp, .45f); Mbr = 3.f; mMetro(sinf(3.14159f * (t - 60) / 40.f) * .8f); }
        if (ev == EV_WHISPER && t >= 40) { float d = 7.f - (t - 40) * .025f; if (d < 2.6f) d = 2.6f; { float rd = rayDist(pa) - .5f; if (d > rd) d = rd; if (d < 1.2f) d = 1.2f; } float x = px_ + fdx * d, y = py_ + fdy * d; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .04f * sinf(fr * .08f), yawp, .45f); Mbr = 3.f; mWhisper(fr * .1f); }
        if (ev == EV_GLARE && t >= 40) { float d = 12.f - t * .035f; if (d < 3.5f) d = 3.5f; { float rd = rayDist(pa) - .5f; if (d > rd) d = rd; if (d < 1.5f) d = 1.5f; } float x = px_ + fdx * d, y = py_ + fdy * d; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .05f, yawp, .45f); Mbr = 1.8f; mEye(fr * .12f); }
        if (ev == EV_STILL) { yawp = atan2f(py_ - stillY, px_ - stillX); setM(stillX, stillY, 0, yawp, .42f); Mbr = 2.2f; mStill(); }
        if (ev == EV_SWARM && t >= 20) for (int i = 0; i < 5; i++) { float u = (t - 20) / 110.f; if (u > 1.3f) continue; float rdl = rayDist(pa) - .4f, d = 9.f * (1 - u) + .3f; if (d > rdl) d = rdl; if (d < .3f) d = .3f; float lat = (i - 2) * .5f, x = px_ + fdx * d - fdy * lat, y = py_ + fdy * d + fdx * lat; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .55f + .12f * sinf(fr * .1f + i), yawp, .5f); Mbr = 6.f; mBat(fr * .7f + i); }
        if (ev == EV_BOSS) { float bd = rayDist(pa) - .6f; if (bd > 3.8f) bd = 3.8f; if (bd < 1.8f) bd = 1.8f; float x = px_ + fdx * bd, y = py_ + fdy * bd; yawp = atan2f(py_ - y, px_ - x); setM(x, y, .05f * sinf(fr * .05f), yawp, .5f); Mbr = bossPhase ? 9.f : 6.5f; mBoss(bossNo() % 5, fr * .1f); }
    }
    if (quality < 2) for (int i = 0; i < nprops; i++) { const Prop *pp = &props[i]; if (hypotf(pp->x - px_, pp->y - py_) > 15) continue;
        if (pp->type == 3 && hypotf(pp->x - px_, pp->y - py_) < 2.4f) continue;
        if (pp->type == 3) { setM(pp->x, pp->y, .86f, 0, .55f); mChandelier(fr * .02f); } else { setM(pp->x, pp->y, 0, pp->type * 1.1f, 1.f); mProp(pp->type); } }
    for (int i = 0; i < npk; i++) if (pk[i].on && hypotf(pk[i].x - px_, pk[i].y - py_) < 16) { setM(pk[i].x, pk[i].y, .04f * sinf(fr * .1f + i), fr * .05f + i, 1.f); mPickup(pk[i].type, 0); }
    flushModels(hor, camz, ambK, fogK, zx);
}
static float ambient(void) {
    if (state == TITLE || state == BESTIARY || state == ACHS) return .55f;
    float k = 1;
    if (state == EVENT) switch (ev) {
        case EV_LURKER: k = t < warnLen ? ((t / 5) % 2 ? 1.f : .14f) : .2f; break;
        case EV_GLARE: k = t < 120 ? ((t / 8) % 2 ? 1.f : .25f) : .3f; break;
        case EV_SNARE: k = t < 60 ? ((t / 3) % 2 ? 1.f : .15f) : .6f; break;
        case EV_WHISPER: k = t < 40 ? ((t / 6) % 2 ? 1.f : .3f) : .35f; break;
        case EV_SKITTER: k = t < 20 ? ((t / 4) % 2 ? 1.f : .2f) : .45f; break;
        case EV_MIMIC: k = t < 150 ? ((t / 10) % 2 ? 1.f : .4f) : .3f; break;
        case EV_FLOOD: k = .7f; break; case EV_DEVOUR: k = (t % 12 < 6) ? .25f : .1f; break;
        case EV_DIM: k = light ? .85f : .08f; break; case EV_CHOIR: k = .55f; break; case EV_BURROW: k = .5f; break; case EV_METRO: k = .5f; break;
        case EV_LEECH: k = .6f; break; case EV_PUPPET: k = .5f; break; case EV_ANGLER: k = .3f; break;
        case EV_TOLL: { bool fz = false; for (int q = 0; q < 3; q++) if (t >= 70 + 60 * q && t <= 98 + 60 * q) fz = true; k = fz ? .3f : .55f; break; }
        case EV_PENDULUM: k = t < 30 ? ((t / 5) % 2 ? 1.f : .3f) : .6f; break; case EV_GALE: k = .55f; break; default: k = .4f; }
    if (dark) k *= light ? 1.f : .3f;
    return k;
}
static void heart(int x, int y, bool on) { int r = on ? 230 : 70, g = on ? 30 : 30, b = on ? 50 : 40; box(x + 1, y, 2, 2, r, g, b, 255); box(x + 5, y, 2, 2, r, g, b, 255); box(x, y + 1, 8, 3, r, g, b, 255); box(x + 1, y + 4, 6, 1, r, g, b, 255); box(x + 2, y + 5, 4, 1, r, g, b, 255); box(x + 3, y + 6, 2, 1, r, g, b, 255); }
static void shapebox(int type, int x0, int y0, int w, int h, int a) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int r, g, b; if (shape(type, x / (float)w, y / (float)h, &r, &g, &b)) { if (a >= 255) pxl(x0 + x, y0 + y, r, g, b); else pxa(x0 + x, y0 + y, r, g, b, a); } } }
static void overlays(void) {
    char b[64];
    if (state != EVENT) return;
    switch (ev) {
        case EV_GLARE: break;
        case EV_DEVOUR: { int g = t * 7 / 10; if (g > 190) g = 190; box(0, 0, 400, g * 6 / 10, 0, 0, 0, 230); box(0, 240 - g * 6 / 10, 400, g * 6 / 10, 0, 0, 0, 230); box(0, 0, g, 240, 0, 0, 0, 230); box(400 - g, 0, g, 240, 0, 0, 0, 230); break; }
        case EV_SNARE: if (t >= 60) { snprintf(b, sizeof b, "PRESS %s!", keyName(snareKey)); txtc(b, 200, 70, 7, 255, 230, 60); } break;
        case EV_SKITTER: if (t >= 20) { snprintf(b, sizeof b, "MASH A!  %d/12", mash); txtc(b, 200, 62, 3, 255, 130, 60); } break;
        case EV_FLOOD: { int h = t * 6 / 10; if (h > 220) h = 220; box(0, 240 - h, 400, h, 30, 80, 200, 130); snprintf(b, sizeof b, "TAP THE SCREEN!  %d/10", taps); txtc(b, 200, 62, 3, 255, 255, 255); break; }
        case EV_PENDULUM: if (t >= 30) { int ps = pendPos(t); box(100, 196, 200, 12, 60, 60, 70, 255); box(170, 196, 60, 12, 60, 200, 80, 255); box(100 + ps - 2, 190, 5, 24, 255, 255, 255, 255); txtc("PRESS A IN THE GREEN!", 200, 160, 3, 255, 230, 120); } break;
        case EV_GALE: { bool l = galeKey == K_LEFT; for (int i = 0; i < 8; i++) { int x = (t * 14 + i * 53) % 400; if (l) x = 400 - x; box(x, 30 + i * 24, 36, 3, 255, 255, 255, 140); } snprintf(b, sizeof b, "HOLD %s!", l ? "LEFT" : "RIGHT"); txtc(b, 200, 90, 6, 255, 255, 255); break; }
        case EV_WHISPER: if (t >= 40) txtc("SHHH... STAY STILL...", 200, 196, 3, 190, 200, 255); break;
        case EV_STILL: txtc("DON'T LOOK AWAY!", 200, 62, 3, 255, 130, 130); break;
        case EV_SWARM: if (t >= 20) txtc("DUCK! HOLD DOWN!", 200, 62, 3, 255, 220, 120); break;
        case EV_DIM: { txtc("BLACKOUT! HOLD SELECT: LIGHT!", 200, 62, 2, 255, 220, 120); int bar = litFrames * 180 / 45; if (bar > 180) bar = 180; box(110, 80, 180, 6, 50, 50, 30, 255); box(110, 80, bar, 6, 255, 230, 110, 255); break; }
        case EV_CHOIR: { txtc("THE SONG PULLS YOU! RUN!", 200, 62, 2, 200, 220, 255); int bar = (int)(hypotf(chX - px_, chY - py_) * 14); if (bar > 180) bar = 180; box(110, 80, 180, 6, 40, 40, 60, 255); box(110, 80, bar, 6, 120, 200, 255, 255); break; }
        case EV_BURROW: if (t >= 50) txtc("GET AWAY FROM THE CRACKS!", 200, 62, 2, 255, 150, 90); break;
        case EV_METRO: { for (int i = 0; i < 4; i++) { int bt = 60 + 40 * i, on = (t >= bt - 9 && t <= bt + 9), dn = i < beatIdx; box(130 + i * 45, 190, 26, 26, dn ? 90 : (on ? 255 : 70), dn ? 230 : (on ? 230 : 70), dn ? 90 : (on ? 70 : 80), 255); } txtc("PRESS A ON EVERY TICK!", 200, 160, 2, 255, 230, 120); break; }
        case EV_LEECH: { snprintf(b, sizeof b, "SHAKE IT OFF! LEFT-RIGHT  %d/10", leechCount); txtc(b, 200, 62, 2, 255, 150, 220); break; }
        case EV_PUPPET: { int t0 = 40 + puppetLen * 28; if (t >= 30 && t < t0) { int i = (t - 30) / 28; if (i < puppetLen && (t - 30) % 28 < 22) { uint32_t k2 = puppetSeq[i]; const char *w = k2 == K_UP ? "UP" : (k2 == K_DOWN ? "DOWN" : (k2 == K_LEFT ? "< LEFT" : "RIGHT >")); txtc(w, 200, 80, 6, 255, 230, 90); } txtc("WATCH ITS HANDS...", 200, 62, 2, 255, 255, 255); }
            else if (t >= t0) { snprintf(b, sizeof b, "NOW COPY IT!  %d/%d", puppetPos, puppetLen); txtc(b, 200, 70, 3, 120, 255, 140); } break; }
        case EV_TOLL: { bool fz = false; for (int q = 0; q < 3; q++) if (t >= 70 + 60 * q && t <= 98 + 60 * q) fz = true; if (fz) { box(0, 0, 400, 240, 160, 0, 0, 70); txtc("FREEZE!", 200, 80, 7, 255, 255, 255); } else txtc("THE BELL SWINGS...", 200, 62, 2, 255, 220, 150); break; }
        case EV_ANGLER: { txtc("DON'T STARE AT THE LIGHT!", 200, 62, 2, 150, 255, 220); int bar = stare * 7; if (bar > 168) bar = 168; box(116, 82, 168, 6, 40, 60, 60, 255); box(116, 82, bar, 6, 90, 255, 200, 255); break; }
        case EV_BOSS: { int bn = bossNo() % 5; box(0, 0, 400, 240, 24, 0, 0, 90); txtc(BOSSN[bn], 200, 6, 2, 255, 100, 100); txtc(bossPhase ? "PHASE 2 - ENRAGED!" : "PHASE 1", 200, 22, 1, 255, bossPhase ? 80 : 180, 80);
            if (t < 60) txtc("GET READY!", 200, 170, 3, 255, 255, 255);
            else { box(20, 164, 360 * btime / (btimeMax > 0 ? btimeMax : 1), 6, 220, 40, 40, 255);
                for (int i = 0; i < blen; i++) { int cx = 200 - blen * 24 + i * 48 + 24; const char *k = keyName(bseq[i]); int sc = i == bpos ? 3 : 2; if (i < bpos) txtc(k, cx, 190, sc, 100, 255, 100); else if (i == bpos) txtc(k, cx, 186, sc, 255, 230, 60); else txtc(k, cx, 190, sc, 255, 255, 255); } }
            break; }
    }
}
void game_draw_top(uint8_t *fb) {
    FB = fb; SW = 400; char b[96];
    if (state == BESTIARY || state == ACHS || state == UPGR) {
        box(0, 0, 400, 240, 10, 10, 15, 255);
        if (state == BESTIARY) {
            if (sel < NMON) { bool seen = (sv.seen >> sel) & 1; txt(seen ? EVN[sel] : "???", 16, 20, 4, 255, 255, 255); txt(seen ? EVT[sel] : "NOT YET ENCOUNTERED.", 16, 90, 2, 200, 200, 200); }
            else { int bi = sel - NMON; bool beat = (sv.bosses >> bi) & 1; txt(beat ? BOSSN[bi] : "??? (BOSS)", 16, 20, 4, 255, 120, 120); snprintf(b, sizeof b, "BOSS OF ROOM %d. REPEAT A %d-BUTTON", (bi + 1) * 20, 4 + bi); txt(beat ? b : "DEFEAT THIS BOSS TO LEARN MORE.", 16, 90, 2, 200, 200, 200); if (beat) txt("SEQUENCE BEFORE TIME RUNS OUT.", 16, 110, 2, 200, 200, 200); }
            snprintf(b, sizeof b, "ENTRY %d / %d", sel + 1, NENT); txt(b, 16, 210, 2, 150, 150, 150);
        } else if (state == ACHS) { int got = 0; for (int i = 0; i < NACH; i++) if ((sv.ach >> i) & 1) got++; snprintf(b, sizeof b, "ACHIEVEMENTS  %d/%d", got, NACH); txt(b, 10, 4, 2, 255, 255, 255);
            for (int i = 0; i < NACH; i++) { bool gt = (sv.ach >> i) & 1; int cx = i < 10 ? 10 : 205, cy = 26 + (i % 10) * 20; snprintf(b, sizeof b, "[%c] %s", gt ? 'X' : ' ', gt ? ACHN[i] : "???"); txt(b, cx, cy, 2, gt ? 120 : 110, gt ? 255 : 110, gt ? 120 : 110); }
        } else { txt("UPGRADES", 10, 4, 3, 255, 255, 255); snprintf(b, sizeof b, "STARS %d", sv.stars); txt(b, 270, 8, 2, 255, 220, 100);
            for (int i = 0; i < NUPG; i++) { int lv = sv.upg[i], y = 30 + i * 28; txt(UPN[i], 10, y, 2, 255, 255, 255); snprintf(b, sizeof b, "LV %d/%d", lv, UPMAX[i]); txt(b, 300, y, 2, 180, 220, 255); txt(UPD[i], 10, y + 15, 1, 170, 170, 170); }
            txt("MUTATORS: DARKNESS, FRAGILE, RUSH. EACH ADDS +50% STARS.", 10, 204, 1, 200, 160, 160); if (msgT > 0) txtc(msg, 200, 220, 2, 255, 255, 255); } 
        return;
    }
    if (state == CARD) { box(0, 0, 400, 240, 0, 0, 0, 255); txtc(FLOORS[floorOf(room)], 200, 80, 5, 255, 255, 255); txtc(FLORE[floorOf(room)], 200, 130, 2, 170, 170, 200); snprintf(b, sizeof b, "ROOMS %d - %d", floorOf(room) * 20 + 1, floorOf(room) * 20 + 20); txtc(b, 200, 160, 2, 140, 140, 140); return; }
    ambK = ambient(); fogK = (dark && !light) ? .2f : (light ? .012f : .016f); render_world();
    overlays();
    if (hiding) { box(0, 0, 400, 100, 0, 0, 0, 255); box(0, 140, 400, 100, 0, 0, 0, 255); for (int x = 0; x < 400; x += 40) box(x, 100, 14, 40, 0, 0, 0, 255); }
    if (eyesClosed) { box(0, 0, 400, 240, 0, 0, 0, 255); txtc("(EYES CLOSED)", 200, 110, 3, 110, 110, 110); }
    if (!hudOff && (state == PLAY || state == EVENT || state == OPENING)) {
        for (int i = 0; i < maxLives; i++) heart(8 + i * 11, 8, i < lives);
        { box(8, 27, 104, 8, 0, 0, 0, 170); int sr = stamina > 35 ? 90 : 235, sg = stamina > 35 ? 220 : 80, sb = 90; if (speedT > 0) { sr = 80; sg = 170; sb = 255; } box(10, 29, (int)stamina, 4, sr, sg, sb, 255); txts("STAMINA", 116, 27, 1, 200, 200, 200); }
        { static const char *HL = "BSKEPC"; static const int HC[6][3] = { {230,60,70}, {80,190,255}, {240,200,70}, {110,230,110}, {190,110,255}, {255,160,60} };
          for (int i = 0; i < 6; i++) { int y = 24 + i * 22, a = inv[i] > 0 ? 240 : 70; box(366, y, 28, 20, 0, 0, 0, 150); box(368, y + 2, 16, 16, HC[i][0], HC[i][1], HC[i][2], a); char lb[2] = { HL[i], 0 }, nb[8]; txt(lb, 373, y + 6, 1, 0, 0, 0); snprintf(nb, sizeof nb, "%d", inv[i]); txts(nb, 386, y + 6, 1, 255, 255, 255); }
          if (speedT > 0) box(366, 24 + 4 * 22 + 19, speedT * 28 / 600, 2, 190, 110, 255, 255); if (candleT > 0) box(366, 24 + 5 * 22 + 19, candleT * 28 / 1800, 2, 255, 160, 60, 255);
          static const char *PL = "LHCBM"; bool po[5] = { lantern, hourglass, luckyCoin, boots, magnet }; for (int i = 0; i < 5; i++) { char pb[2] = { PL[i], 0 }; txts(pb, 8 + i * 9, 38, 1, po[i] ? 255 : 80, po[i] ? 220 : 80, po[i] ? 100 : 80); } }
        if (lives == 1 && maxLives > 1) { int pa2 = (int)(40 + 30 * sinf(fr * .12f)); box(0, 0, 400, 10, 200, 0, 0, pa2); box(0, 230, 400, 10, 200, 0, 0, pa2); box(0, 0, 10, 240, 200, 0, 0, pa2); box(390, 0, 10, 240, 200, 0, 0, pa2); }
        if (state == PLAY && room == 1 && tutT < 420) { txtc("CIRCLE PAD: WALK    B: SPRINT", 200, 172, 2, 255, 255, 255); txtc("A: DOORS + CLOSETS    START: PAUSE", 200, 188, 2, 255, 255, 255); }
        if (shields) { snprintf(b, sizeof b, "SHIELD x%d", shields); txts(b, 8, 20, 1, 120, 200, 255); }
        snprintf(b, sizeof b, "ROOM %d", room); txts(b, 392 - tw(b, 2), 8, 2, 255, 255, 255);
        if (state != OPENING && !hiding && !eyesClosed) { float d; int tx, ty, tile = probe(&d, &tx, &ty); const char *p = 0;
            if (tile == 5 && d < 1.7f && state == PLAY) p = (locked && !hasKey) ? "LOCKED" : "A: OPEN DOOR"; else if (tile == 3 && d < 1.6f) p = "A: HIDE"; else if (tile == 2 && d < 1.6f && state == PLAY && !looted[ty][tx]) p = "A: SEARCH CRATE";
            if (p) txtc(p, 200, 150, 2, 255, 255, 255); }
        if (hiding) txtc("A: LEAVE CLOSET", 200, 150, 2, 255, 255, 255);
        if (state == EVENT && ev != EV_BOSS && t > 4 && t < 150 && ev != EV_SNARE) txtc(EVH[ev], 200, 36, 2, 255, 90, 90);
        if (stKind == 1 && lockType == 1 && hypotf(px_ - (stx + .5f), py_ - (sty + .5f)) < 2.3f) for (int i = 0; i < 3; i++) box(170 + i * 22, 190, 14, 14, pat[i] ? 255 : 50, pat[i] ? 230 : 50, pat[i] ? 80 : 50, 255);
        if (msgT > 0) txtc(msg, 200, 216, 2, 255, 255, 255);
        if (dark && !light && state == PLAY) txtc("DARK ROOM - HOLD SELECT FOR LIGHT", 200, 36, 1, 255, 230, 120);
    }
    if (flash > 0) box(0, 0, 400, 240, 200, 0, 0, flash * 5);
    if (fade > 0 && state != CARD) box(0, 0, 400, 240, 0, 0, 0, (int)(fade * 255));
    if (state == OPENING) box(0, 0, 400, 240, 0, 0, 0, t > 18 ? (t - 18) * 20 : 0);
    if (state == TITLE) { box(0, 0, 400, 240, 0, 0, 0, 120); txtc("HALLWAY 100", 200, 36, 7, 255, 255, 255); txtc("PRESS A TO BEGIN", 200, 112, 3, 230, 230, 230); snprintf(b, sizeof b, "< %s >", DIFFN[diff]); txtc(b, 200, 150, 2, 255, 200, 100); txtc("X: BESTIARY  Y: ACHIEVEMENTS  R: UPGRADES", 200, 198, 2, 180, 180, 180); snprintf(b, sizeof b, "STARS %d", sv.stars); txts(b, 392 - tw(b, 2), 8, 2, 255, 220, 100); }
    if (state == DEAD) { box(0, 0, 400, 240, 120, 0, 0, 225); txtc("YOU DIED", 200, 70, 7, 255, 255, 255); snprintf(b, sizeof b, "REACHED ROOM %d   GOLD %d", room, gold); txtc(b, 200, 140, 2, 255, 220, 220); snprintf(b, sizeof b, "STARS EARNED +%d", lastStars); txtc(b, 200, 160, 2, 255, 220, 100); txtc("PRESS A", 200, 180, 2, 255, 255, 255); }
    if (state == WIN) { box(0, 0, 400, 240, 0, 0, 0, 255); txtc("YOU ESCAPED!", 200, 50, 6, 255, 255, 120); txtc("THE VOID WARDEN FALLS. THE HALL ENDS.", 200, 120, 2, 220, 220, 220); snprintf(b, sizeof b, "GOLD %d   DODGED %d", gold, dodged); txtc(b, 200, 150, 2, 220, 220, 220); snprintf(b, sizeof b, "STARS EARNED +%d", lastStars); txtc(b, 200, 170, 2, 255, 220, 100); txtc("TRY ENDLESS MODE!", 200, 190, 2, 180, 180, 255); }
    if (paused) { box(0, 0, 400, 240, 0, 0, 0, 185); txtc("PAUSED", 200, 30, 6, 255, 255, 255); txtc("START OR A: RESUME", 200, 100, 2, 220, 220, 220); snprintf(b, sizeof b, "X: SOUND %s", sv.soundOff ? "OFF" : "ON"); txtc(b, 200, 124, 2, 255, 220, 120);
        snprintf(b, sizeof b, "Y: TURN SPEED %s", sv.turn == 0 ? "SLOW" : (sv.turn == 2 ? "FAST" : "NORMAL")); txtc(b, 200, 148, 2, 255, 220, 120); txtc("B: QUIT TO TITLE (EARN STARS)", 200, 180, 2, 220, 220, 220); }
    if (achT > 0) { box(40, 214, 320, 22, 0, 0, 0, 235); snprintf(b, sizeof b, "ACHIEVEMENT: %s", achText); txtc(b, 200, 220, 2, 255, 220, 100); }
}

// ---------------------------------------------------------------- bottom screen
void game_draw_bottom(uint8_t *fb) {
    FB = fb; SW = 320; char b[96]; box(0, 0, 320, 240, 15, 15, 20, 255);
    if (state == TITLE) { snprintf(b, sizeof b, "BEST ROOM %d/%d   ENDLESS %d", sv.best, LAST_ROOM, sv.bestEndless); txt(b, 10, 10, 2, 255, 255, 255); snprintf(b, sizeof b, "RUNS %d  DEATHS %d  ESCAPES %d", sv.runs, sv.deaths, sv.wins); txt(b, 10, 30, 2, 190, 190, 190);
        txt("CIRCLE PAD / D-PAD: MOVE + TURN", 10, 70, 2, 160, 160, 160); txt("A: OPEN DOORS, HIDE IN CLOSETS", 10, 88, 2, 160, 160, 160); txt("Y: BANDAGE  SELECT: FLASHLIGHT", 10, 106, 2, 160, 160, 160); txt("TOUCH: CABINETS, LEVERS, SHOP", 10, 124, 2, 160, 160, 160); txt("R: UPGRADES AND MUTATORS", 10, 178, 2, 255, 220, 120); txt("LEFT/RIGHT: DIFFICULTY", 10, 142, 2, 160, 160, 160); return; }
    if (state == BESTIARY) { txt("BESTIARY", 10, 10, 3, 255, 255, 255); txt("LEFT/RIGHT: BROWSE", 10, 60, 2, 180, 180, 180); txt("B: BACK", 10, 80, 2, 180, 180, 180); return; }
    if (state == ACHS) { txt("B: BACK", 8, 6, 1, 180, 180, 180); for (int i = 0; i < NACH; i++) { bool gt = (sv.ach >> i) & 1; snprintf(b, sizeof b, "%s: %s", ACHN[i], ACHD[i]); txt(b, 8, 20 + i * 10, 1, gt ? 120 : 110, gt ? 255 : 110, gt ? 120 : 110); } return; }
    if (state == UPGR) { snprintf(b, sizeof b, "UPGRADES - TAP TO BUY    STARS %d", sv.stars); txt(b, 8, 8, 1, 255, 220, 100);
        for (int i = 0; i < NUPG; i++) { int y = 26 + i * 24, lv = sv.upg[i]; bool mx = lv >= UPMAX[i]; box(8, y, 304, 22, 50, 40, 30, 255); txt(UPN[i], 14, y + 4, 1, 255, 255, 255); snprintf(b, sizeof b, "LV %d/%d", lv, UPMAX[i]); txt(b, 14, y + 13, 1, 190, 190, 190);
            if (mx) txt("MAXED", 250, y + 8, 1, 120, 255, 120); else { bool ok = sv.stars >= UPCOST[i][lv]; snprintf(b, sizeof b, "COST %d STARS", UPCOST[i][lv]); txt(b, 200, y + 8, 1, ok ? 255 : 150, ok ? 220 : 150, 100); } }
        txt("MUTATORS (BONUS STARS):", 8, 176, 1, 200, 200, 200); static const char *MN[3] = { "DARKNESS", "FRAGILE", "RUSH" };
        for (int k = 0; k < 3; k++) { bool on = (sv.mods >> k) & 1; box(8 + k * 104, 190, 98, 22, on ? 140 : 50, on ? 50 : 40, on ? 50 : 40, 255); txtc(MN[k], 8 + k * 104 + 49, 198, 1, 255, 255, 255); }
        txt("B: BACK", 8, 222, 1, 180, 180, 180); return; }
    if (state == CARD) { txtc("A: CONTINUE", 160, 110, 2, 180, 180, 180); return; }
    bool nearSt = (state == PLAY || state == EVENT) && stKind > 0 && !hiding && hypotf(px_ - (stx + .5f), py_ - (sty + .5f)) < 2.3f;
    snprintf(b, sizeof b, "ROOM %d/%d", room > LAST_ROOM ? LAST_ROOM : room, LAST_ROOM); if (ENDLESS) snprintf(b, sizeof b, "ROOM %d  ENDLESS", room);
    txt(b, 8, 6, 2, 255, 255, 255); txt(FLOORS[floorOf(room)], 200, 8, 1, 160, 160, 210);
    snprintf(b, sizeof b, "LIVES %d/%d  SHIELD %d  GOLD %d", lives, maxLives, shields, gold); txt(b, 8, 24, 1, 210, 210, 210);
    snprintf(b, sizeof b, "BANDAGE(Y) %d  KEYS %d  LANTERN %c  HOURGLASS %c", bandages, skeletons, lantern ? 'Y' : 'N', hourglass ? 'Y' : 'N'); txt(b, 8, 34, 1, 170, 170, 170);
    if (dark) { snprintf(b, sizeof b, "FLASHLIGHT %d%%  (HOLD SELECT)", battery); txt(b, 8, 44, 1, 255, 230, 120); }
    if (nearSt) {
        if (stKind == 1) { txt(lockType == 0 ? "SEARCH THE CABINET - TAP A DRAWER:" : "MATCH THE LIGHTS - TAP THE LEVERS:", 8, 80, 1, 255, 200, 90);
            for (int i = 0; i < 3; i++) { int x = 15 + i * 100;
                if (lockType == 0) { box(x, 120, 90, 70, opened[i] ? 40 : 110, opened[i] ? 28 : 72, opened[i] ? 20 : 40, 255); if (!opened[i]) box(x + 38, 150, 14, 6, 220, 200, 80, 255); else txtc(drawer[i] == 1 ? "KEY" : (drawer[i] == 2 ? "GOLD" : "EMPTY"), x + 45, 148, 2, 255, 255, 255); }
                else { box(x, 120, 90, 70, 45, 45, 60, 255); box(x + 40, cur[i] ? 126 : 152, 10, 34, 210, 210, 220, 255); txtc(cur[i] ? "ON" : "OFF", x + 45, 108, 2, cur[i] ? 255 : 140, cur[i] ? 230 : 140, cur[i] ? 80 : 140); } } }
        else if (stKind == 3) { txt(chestOpen ? "THE CHEST IS EMPTY." : "A CHEST! TAP IT:", 8, 80, 1, 255, 220, 120); box(110, 120, 100, 60, chestOpen ? 60 : 150, chestOpen ? 40 : 100, chestOpen ? 20 : 40, 255); box(110, 120, 100, 14, 90, 60, 25, 255); box(155, 135, 10, 10, 230, 210, 90, 255); }
        else if (stKind == 4) { txt(fountainUsed ? "THE FOUNTAIN HAS RUN DRY." : "A FOUNTAIN! TAP TO DRINK:", 8, 80, 1, 140, 200, 255); box(110, 150, 100, 30, 120, 120, 130, 255); box(118, 130, 84, 24, fountainUsed ? 40 : 60, fountainUsed ? 50 : 130, fountainUsed ? 70 : 230, 255); }
        else if (stKind == 5) { txtc("THE LUCKY HALL - PICK A BET, THEN SPIN!", 160, 66, 1, 230, 160, 255);
            for (int i = 0; i < 3; i++) { int x = 60 + i * 70; box(x, 82, 60, 60, 30, 20, 50, 255); box(x + 2, 84, 56, 56, (spinT > 0 && spinT > 10 * (i + 1)) ? 70 : 20, 20, 40, 255); static const char SY[5] = { '7', '*', '#', '+', '?' }; char sb[2] = { SY[reel[i] % 5], 0 }; txtc(sb, x + 30, 96, 6, 255, 230, 100); }
            for (int i = 0; i < 3; i++) { int x = 20 + i * 95, bv = i == 0 ? 10 : (i == 1 ? 25 : 50); char bb[16]; box(x, 150, 85, 22, betSel == bv ? 140 : 50, betSel == bv ? 100 : 40, 30, 255); snprintf(bb, sizeof bb, "BET %d", bv); txtc(bb, x + 42, 158, 1, 255, 255, 255); }
            box(110, 180, 100, 30, spinT > 0 ? 60 : 160, spinT > 0 ? 60 : 50, spinT > 0 ? 60 : 200, 255); txtc("SPIN", 160, 190, 2, 255, 255, 255); txtc("3 MATCH PAYS x15    2 MATCH PAYS x3", 160, 218, 1, 200, 200, 160); }
        else if (stKind == 2) {
            static const char *TAB[3] = { "ITEMS", "UPGRADES", "SELL" };
            static const char *IN[12] = { "BANDAGE 10G", "SHIELD 20G", "SKEL KEY 15G", "BATTERY 12G", "SPEED POTION 18G", "CANDLE 14G", "LANTERN 40G", "HOURGLASS 30G", "LUCKY COIN 25G", "BOOTS 35G", "MAGNET 28G", "VITALITY 60G" };
            static const char *ID[12] = { "+1 LIFE (Y)", "BLOCKS 1 HIT", "OPENS A LOCK", "FLASHLIGHT +60", "FAST SPRINT (X)", "LIGHT 30 SEC", "+30 REACTION", "+30 REACTION", "+50% GOLD", "STAMINA LASTS", "PULLS COINS", "+1 MAX LIFE" };
            static const char *SN[6] = { "BANDAGE", "SHIELD", "SKEL KEY", "BATTERY", "SPEED POTION", "CANDLE" }; static const int SV[6] = { 5, 10, 7, 6, 9, 7 };
            for (int i = 0; i < 3; i++) { box(8 + i * 104, 60, 98, 16, shopPage == i ? 120 : 50, shopPage == i ? 90 : 40, 30, 255); txtc(TAB[i], 8 + i * 104 + 49, 64, 1, 255, 255, 255); }
            for (int i = 0; i < 6; i++) { int x = 15 + (i % 2) * 160, y = 80 + (i / 2) * 38; box(x, y, 145, 34, 60, 45, 30, 255);
                if (shopPage == 2) { char sb[40]; txt(SN[i], x + 6, y + 6, 1, 255, 255, 255); snprintf(sb, sizeof sb, "OWN %d  SELL %dG", inv[i], SV[i]); txt(sb, x + 6, y + 20, 1, 200, 200, 170); }
                else { int k = shopPage * 6 + i; txt(IN[k], x + 6, y + 6, 1, 255, 255, 255); txt(ID[k], x + 6, y + 20, 1, 200, 200, 170); } } }
    } else {
        int ox = 12, oy = 62, cs = 160 / RH; if (cs > 8) cs = 8; if (cs * RW > 80) cs = 80 / RW;                                       // minimap
        for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) { int tl = map[y][x], r = 28, g = 28, bl = 36; if (tl == 1) { r = 80; g = 80; bl = 96; } else if (tl == 2) { r = 120; g = 84; bl = 46; } else if (tl == 3) { r = 130; g = 70; bl = 170; } else if (tl == 4) { r = 220; g = 180; bl = 60; } else if (tl == 5) { r = 60; g = 200; bl = 90; if (locked && !hasKey) { r = 220; g = 50; bl = 50; } g = locked && !hasKey ? 50 : 200; }
            box(ox + x * cs, oy + y * cs, cs - 1, cs - 1, r, g, bl, 255); }
        int pxm = ox + (int)(px_ * cs), pym = oy + (int)(py_ * cs); box(pxm - 2, pym - 2, 5, 5, 255, 255, 255, 255); box(pxm + (int)(cosf(pa) * 6) - 1, pym + (int)(sinf(pa) * 6) - 1, 3, 3, 255, 90, 90, 255);
        txt("MAP", 12, 50, 1, 150, 150, 150);
        txt("ITEMS - TAP TO USE", 100, 50, 1, 200, 200, 200);
        { static const char *NM[6] = { "BANDAGE (Y)", "SHIELD (AUTO)", "SKEL KEY (AUTO)", "BATTERY", "SPEED (X)", "CANDLE" };
          for (int i = 0; i < 6; i++) { int y = 60 + i * 20, on = inv[i] > 0; char ib[48]; box(100, y, 212, 18, on ? 60 : 32, on ? 50 : 32, on ? 36 : 34, 255); snprintf(ib, sizeof ib, "%s  x%d", NM[i], inv[i]); txt(ib, 106, y + 6, 1, on ? 255 : 120, on ? 255 : 120, on ? 255 : 120); } }
        { char pb[64]; snprintf(pb, sizeof pb, "LANTERN %c HOURGLASS %c COIN %c BOOTS %c MAGNET %c", lantern ? 'Y' : 'N', hourglass ? 'Y' : 'N', luckyCoin ? 'Y' : 'N', boots ? 'Y' : 'N', magnet ? 'Y' : 'N'); txt(pb, 100, 184, 1, 170, 170, 170); }
        if (state == EVENT && ev != EV_BOSS) txt(EVT[ev], 8, 212, 1, 255, 120, 120);
        if (state == EVENT && ev == EV_BOSS) txt("BOSS! PRESS THE BUTTONS IN ORDER!", 8, 212, 1, 255, 120, 120);
        txt("B: SPRINT  A: INTERACT  START: PAUSE", 100, 196, 1, 130, 130, 130);
    }
    if (msgT > 0) txt(msg, 8, 224, 1, 255, 255, 255);
    if (state == DEAD || state == WIN) txt("PRESS A TO RETURN TO THE TITLE", 8, 200, 1, 255, 255, 255);
}

// ---------------------------------------------------------------- init + debug hooks
void game_init(uint32_t seed) {
    rs = seed ? seed : 1; gen_sounds(); sv.turn = 1; gen_textures(); gen_variants(); for (int i = 0; i < 300; i++) BAND[i] = (int)(172 + 84 * (.5f + .5f * cosf(i / 16.f * 2.0944f))); state = TITLE; room = 1; shop = locked = dark = chest = fountain = false; stKind = 0; genRoom(); pa = -PI / 2; fade = 0; sv.magic = SAVEMAGIC;
}
void game_dbg_info(DbgInfo *d) {
    d->px = px_; d->py = py_; d->pa = pa; d->state = state; d->ev = ev; d->t = t; d->room = room; d->hiding = hiding; d->stkind = stKind; d->stx = stx; d->sty = sty; d->lockType = lockType; d->hasKey = hasKey;
    for (int i = 0; i < 3; i++) d->pat[i] = pat[i]; d->nclosets = nclosets; for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) d->closets[i][k] = closets[i][k];
    d->lx = doorX + .5f; d->doorx = doorX; d->startx = startX; d->starty = startY; d->stax = stax_; d->stay = stay_; d->layout = layout; d->gold = gold; d->bossPhase = bossPhase; d->runActive = runActive; d->stars = sv.stars; d->plen = puppetLen; d->ppos = puppetPos; d->leech = leechCount; d->tint = tintId; for (int i = 0; i < 6; i++) d->pseq[i] = puppetSeq[i]; d->chx = chX; d->chy = chY; d->burx = burX; d->bury = burY; d->rw = RW; d->rh = RH; d->stillx = stillX; d->stilly = stillY; d->blen = blen; d->bpos = bpos; d->nearSt = hypotf(px_ - (stx + .5f), py_ - (sty + .5f)) < 2.3f; d->locked = locked; d->dark = dark; for (int i = 0; i < 8; i++) d->bseq[i] = bseq[i];
    d->keyDrawer = 0; for (int i = 0; i < 3; i++) if (drawer[i] == 1) d->keyDrawer = i; d->snareKey = snareKey; d->galeKey = galeKey; d->lives = lives; d->paused = paused; d->coins = coinsRun; d->npk = npk;
}
void game_dbg_room(int r, int dif) { diff = dif; maxLives = dif == 0 ? 5 : (dif == 2 ? 1 : 3); if (lives <= 0 || state == TITLE) lives = maxLives; room = r; enterRoom(); if (state == CARD) state = afterCard; pendingEvent = false; msgT = 0; fade = 0; }
void game_dbg_event(int e) { if (e == EV_BOSS) startBoss(); else beginEvent(e); }
void game_dbg_give(int g, int mask) { gold = g; memset(inv, 0, sizeof inv); lantern = mask & 1; hourglass = (mask & 2) != 0; luckyCoin = (mask & 4) != 0; boots = (mask & 8) != 0; magnet = (mask & 16) != 0; }
int game_dbg_next(float tx, float ty, float *wx, float *wy) {
    bfs((int)tx, (int)ty); int cx = (int)px_, cy = (int)py_; *wx = tx; *wy = ty; if (cx < 0 || cy < 0 || cx >= RW || cy >= RH || bdist[cy][cx] <= 0) return -1;
    static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] == bdist[cy][cx] - 1) { *wx = nx + .5f; *wy = ny + .5f; break; } } return bdist[cy][cx];
}
int game_dbg_flee(float fx, float fy, float *wx, float *wy) {
    bfs((int)fx, (int)fy); int cx = (int)px_, cy = (int)py_; *wx = px_; *wy = py_; if (cx < 0 || cy < 0 || cx >= RW || cy >= RH || bdist[cy][cx] < 0) return -1;
    static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int best = bdist[cy][cx]; for (int k = 0; k < 4; k++) { int nx = cx + DX[k], ny = cy + DY[k]; if (nx >= 0 && ny >= 0 && nx < RW && ny < RH && bdist[ny][nx] > best) { best = bdist[ny][nx]; *wx = nx + .5f; *wy = ny + .5f; } } return bdist[cy][cx];
}
int game_dbg_far(float fx, float fy, float *tx, float *ty) {   // far from (fx,fy) but still reachable by the player first (a safe place to flee to)
    static int pd[MAXH][MAXW]; bfs((int)px_, (int)py_); memcpy(pd, bdist, sizeof pd); bfs((int)fx, (int)fy); int bx = -1, by = -1, best = -1, fb = -1, fx2 = -1, fy2 = -1;
    for (int y = 0; y < RH; y++) for (int x = 0; x < RW; x++) { if (bdist[y][x] > fb) { fb = bdist[y][x]; fx2 = x; fy2 = y; } if (bdist[y][x] >= 0 && pd[y][x] >= 0 && bdist[y][x] >= pd[y][x] + 2 && bdist[y][x] > best) { best = bdist[y][x]; bx = x; by = y; } }
    if (bx < 0) { bx = fx2; by = fy2; best = fb; } *tx = bx + .5f; *ty = by + .5f; return best;
}
void game_dbg_layout(int l) { forceLayout = l; }
void game_set_quality(int q) { quality = q < 0 ? 0 : (q > 2 ? 2 : q); }
void game_dbg_hud(int on) { hudOff = !on; }
void game_dbg_lock(int l, int lt) { locked = l; lockType = lt; hasKey = false; stKind = l ? 1 : 0; dark = false; genRoom(); }
