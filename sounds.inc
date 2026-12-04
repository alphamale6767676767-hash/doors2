// ---- procedural sound effects: 22050 Hz mono PCM16, generated at startup (no audio files needed). Included by game.c ----
#define SNDRATE 22050
static int16_t sndpool[240000]; static int sndoff[SND_COUNT], sndlen[SND_COUNT], sndused; static uint32_t nrs = 12345u;
static float nrand(void) { nrs = nrs * 1664525u + 1013904223u; return ((nrs >> 8) & 0xFFFF) / 32768.f - 1.f; }
static int16_t clip16(float v) { if (v > 1.f) v = 1.f; if (v < -1.f) v = -1.f; return (int16_t)(v * 30000.f); }
static int16_t *sbeg(int id, float secs) { int n = (int)(secs * SNDRATE); sndoff[id] = sndused; sndlen[id] = n; sndused += n; return &sndpool[sndoff[id]]; }
static void gen_sounds(void) {
    const float TP = 6.2831853f; sndused = 0; nrs = 12345u; int16_t *o; int n;
    o = sbeg(S_FOOT, .10f); n = sndlen[S_FOOT]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16((sinf(TP * (90 - 300 * t) * t) * expf(-t * 45) * .9f + nrand() * expf(-t * 80) * .35f) * .8f); }
    o = sbeg(S_DOOR, .70f); n = sndlen[S_DOOR]; { float ph = 0, lp = 0; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, f = 95 + 35 * sinf(TP * 4 * t); ph += TP * f / SNDRATE; if (ph > TP) ph -= TP; float s = (ph / 3.14159f - 1.f) * .5f + nrand() * .12f; lp += (s - lp) * .25f; o[i] = clip16(lp * sinf(3.14159f * t / .7f) * .9f); } }
    o = sbeg(S_COIN, .25f); n = sndlen[S_COIN]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16((sinf(TP * 1320 * t) + .6f * sinf(TP * 1980 * t)) * expf(-t * 12) * .45f); }
    o = sbeg(S_HURT, .35f); n = sndlen[S_HURT]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16(nrand() * expf(-t * 9) * .6f + sinf(TP * (140 - 100 * t) * t) * expf(-t * 7) * .6f); }
    o = sbeg(S_HEART, .30f); n = sndlen[S_HEART]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, t2 = t - .14f; float v = sinf(TP * 55 * t) * expf(-t * 22); if (t2 > 0) v += .8f * sinf(TP * 52 * t2) * expf(-t2 * 22); o[i] = clip16(v * .9f); }
    o = sbeg(S_STING, .90f); n = sndlen[S_STING]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16(((sinf(TP * 220 * t) + sinf(TP * 233 * t) + .7f * sinf(TP * 466 * t)) * .3f + nrand() * expf(-t * 18) * .3f) * expf(-t * 3.5f)); }
    o = sbeg(S_HIDE, .25f); n = sndlen[S_HIDE]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16(sinf(TP * (160 - 180 * t) * t) * expf(-t * 28) * .9f + nrand() * expf(-t * 60) * .3f); }
    o = sbeg(S_BUY, .35f); n = sndlen[S_BUY]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, t2 = t - .07f; float v = sinf(TP * 880 * t) * expf(-t * 14); if (t2 > 0) v += sinf(TP * 1320 * t2) * expf(-t2 * 14); o[i] = clip16(v * .5f); }
    o = sbeg(S_ACH, .60f); n = sndlen[S_ACH]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, v = 0; static const float F[3] = { 523, 659, 784 }; for (int k = 0; k < 3; k++) { float tk = t - k * .15f; if (tk > 0) v += sinf(TP * F[k] * tk) * expf(-tk * 7); } o[i] = clip16(v * .5f); }
    o = sbeg(S_OK, .15f); n = sndlen[S_OK]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16((sinf(TP * 880 * t) + .3f * sinf(TP * 1760 * t)) * expf(-t * 14) * .5f); }
    o = sbeg(S_BAD, .25f); n = sndlen[S_BAD]; { float ph = 0; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; ph += TP * 110 / SNDRATE; if (ph > TP) ph -= TP; o[i] = clip16(((ph / 3.14159f - 1.f) * .5f + nrand() * .2f) * expf(-t * 8) * .8f); } }
    o = sbeg(S_BELL, 1.00f); n = sndlen[S_BELL]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; static const float R[4] = { 1, 2.f, 2.76f, 5.4f }, A[4] = { 1, .6f, .4f, .3f }, D[4] = { 3, 4, 5, 7 }; float v = 0; for (int k = 0; k < 4; k++) v += A[k] * sinf(TP * 392 * R[k] * t) * expf(-t * D[k]); o[i] = clip16(v * .35f); }
    o = sbeg(S_TICK, .06f); n = sndlen[S_TICK]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16(nrand() * expf(-t * 90) * .5f + sinf(TP * 1800 * t) * expf(-t * 60) * .3f); }
    o = sbeg(S_CLICK, .05f); n = sndlen[S_CLICK]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16(nrand() * expf(-t * 140) * .5f); }
    o = sbeg(S_WIN, 1.00f); n = sndlen[S_WIN]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, v = 0; static const float F[4] = { 523, 659, 784, 1046 }; for (int k = 0; k < 4; k++) { float tk = t - k * .18f; if (tk > 0) v += (sinf(TP * F[k] * tk) + .3f * sinf(TP * F[k] * 2 * tk)) * expf(-tk * 3.5f); } o[i] = clip16(v * .35f); }
    o = sbeg(S_DEATH, 1.00f); n = sndlen[S_DEATH]; { float ph = 0; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE, f = 220 - 180 * t; ph += TP * f / SNDRATE; if (ph > TP) ph -= TP; o[i] = clip16((sinf(ph) * expf(-t * 2.2f) * .7f + nrand() * expf(-t * 5) * .3f)); } }
    o = sbeg(S_DRONE, 3.00f); n = sndlen[S_DRONE]; for (int i = 0; i < n; i++) { float t = i / (float)SNDRATE; o[i] = clip16((.35f * sinf(TP * 54 * t) + .25f * sinf(TP * 81 * t) + .2f * sinf(TP * 57 * t)) * (.75f + .25f * sinf(TP * t / 3.f)) * .8f); }
}
const int16_t *game_sound_data(int id, int *nsamples) { if (id < 0 || id >= SND_COUNT) { *nsamples = 0; return 0; } *nsamples = sndlen[id]; return &sndpool[sndoff[id]]; }
