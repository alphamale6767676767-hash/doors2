#pragma once
#include <stdint.h>
#include <stdbool.h>
// key bits match libctru's KEY_* values
#define K_A (1u<<0)
#define K_B (1u<<1)
#define K_SELECT (1u<<2)
#define K_START (1u<<3)
#define K_RIGHT (1u<<4)
#define K_LEFT (1u<<5)
#define K_UP (1u<<6)
#define K_DOWN (1u<<7)
#define K_R (1u<<8)
#define K_L (1u<<9)
#define K_X (1u<<10)
#define K_Y (1u<<11)
#define K_TOUCH (1u<<20)
enum { EV_LURKER, EV_GLARE, EV_SNARE, EV_WHISPER, EV_SKITTER, EV_MIMIC, EV_FLOOD, EV_DEVOUR, EV_PENDULUM, EV_GALE, EV_STILL, EV_SWARM, EV_DIM, EV_CHOIR, EV_BURROW, EV_METRO, EV_LEECH, EV_PUPPET, EV_TOLL, EV_ANGLER, EV_BOSS };
typedef struct { int magic, best, bestEndless, deaths, wins, runs, seen, bosses, ach, stars, starsTotal, upg[6], soundOff, turn, mods; } Save;
#define SND_COUNT 17
#define SND_DRONE 16
int game_next_sound(void);                         // next queued sound effect id, or -1
const int16_t *game_sound_data(int id, int *n);    // 22050 Hz mono PCM16 samples for a sound (id 16 = looping ambient drone)
typedef struct { uint32_t down, held; int tx, ty; int cx, cy; } Input;   // cx,cy: circle pad -156..156 (cy>0 = up)
extern Save sv;
extern int g_saveDirty;
extern int g_quit;
void game_init(uint32_t seed);
void game_update(const Input *in);
void game_draw_top(uint8_t *fb);      // 400x240, 3DS native: BGR8, column-major, origin bottom-left
void game_draw_bottom(uint8_t *fb);   // 320x240, same format
// debug / trailer hooks
typedef struct { float px, py, pa; int state, ev, t, room, hiding, stkind, stx, sty, lockType, hasKey, pat[3], closets[4][4], nclosets, blen, bpos, nearSt, locked, dark; unsigned bseq[8]; int rw, rh, keyDrawer, lives, paused, coins, npk; float lx, stillx, stilly, chx, chy, burx, bury; int doorx, startx, starty, stax, stay, layout, plen, ppos, leech, tint; unsigned pseq[6]; uint32_t snareKey, galeKey; int gold, bossPhase, runActive, stars; } DbgInfo;
void game_dbg_info(DbgInfo *d);
void game_dbg_room(int room, int diff);
void game_dbg_event(int ev);
void game_dbg_lock(int locked, int lockType);
void game_dbg_hud(int on);
void game_dbg_give(int gold, int mask);
int game_dbg_next(float tx, float ty, float *wx, float *wy);   // next floor waypoint from the player towards a target
int game_dbg_flee(float fx, float fy, float *wx, float *wy);   // next waypoint moving away from a point
int game_dbg_far(float fx, float fy, float *tx, float *ty);   // farthest reachable floor cell from a point
void game_dbg_layout(int l);     // force a room layout (-1 = random)
void game_set_quality(int q);   // 0 = best, 1 = faster, 2 = fastest (used for slower 3DS models)
