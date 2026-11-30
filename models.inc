// ---- software 3D mesh models (all original designs). Included by game.c ----
typedef struct { float v[3][3]; float n[3]; float br; uint8_t c[3]; uint8_t em; } Tri;
typedef struct { float sx[3], sy[3], tz[3], key; uint8_t c[3]; } Proj;
#define MAXTRI 1400
static Tri TR[MAXTRI]; static Proj PJ[MAXTRI]; static int ntr, triBudget = MAXTRI;
static float Mox, Moy, Moz, Mc = 1, Ms, Msc = 1, Mbr = 1.f;
static void setM(float x, float y, float z, float yaw, float sc) { Mox = x; Moy = y; Moz = z; Mc = cosf(yaw); Ms = sinf(yaw); Msc = sc; }
static void toW(const float *l, float *o) { float x = l[0] * Msc, y = l[1] * Msc; o[0] = Mox - x * Ms + y * Mc; o[1] = Moy + x * Mc + y * Ms; o[2] = Moz + l[2] * Msc; }
static void addTri(const float *a, const float *b, const float *c, const float *n, int r, int g, int bl, int em) {
    if (ntr >= triBudget) return; Tri *t = &TR[ntr++]; toW(a, t->v[0]); toW(b, t->v[1]); toW(c, t->v[2]);
    t->n[0] = -n[0] * Ms + n[1] * Mc; t->n[1] = n[0] * Mc + n[1] * Ms; t->n[2] = n[2]; t->br = Mbr; t->c[0] = (uint8_t)r; t->c[1] = (uint8_t)g; t->c[2] = (uint8_t)bl; t->em = (uint8_t)em;
}
static void obb(const float *c, const float *u, const float *v, const float *w, float hx, float hy, float hz, int r, int g, int b, int em) {
    float p[8][3];
    for (int i = 0; i < 8; i++) { float sx = (i & 1) ? 1.f : -1.f, sy = (i & 2) ? 1.f : -1.f, sz = (i & 4) ? 1.f : -1.f; for (int k = 0; k < 3; k++) p[i][k] = c[k] + sx * hx * u[k] + sy * hy * v[k] + sz * hz * w[k]; }
    static const int F[6][4] = { {1,3,7,5}, {0,4,6,2}, {2,6,7,3}, {0,1,5,4}, {4,5,7,6}, {0,2,3,1} };
    for (int f = 0; f < 6; f++) { float n[3]; const float *ax = f < 2 ? u : (f < 4 ? v : w); float sg = (f & 1) ? -1.f : 1.f; for (int k = 0; k < 3; k++) n[k] = ax[k] * sg;
        addTri(p[F[f][0]], p[F[f][1]], p[F[f][2]], n, r, g, b, em); addTri(p[F[f][0]], p[F[f][2]], p[F[f][3]], n, r, g, b, em); }
}
static void P_box(float cx, float cy, float cz, float hx, float hy, float hz, int r, int g, int b, int em) {
    static const float U[3] = { 1, 0, 0 }, V[3] = { 0, 1, 0 }, Wv[3] = { 0, 0, 1 }; float c[3] = { cx, cy, cz }; obb(c, U, V, Wv, hx, hy, hz, r, g, b, em);
}
static void P_limb(float px, float py, float pz, float len, float hw, float a, float bz, int r, int g, int b, int em, float *endp) {
    float d[3] = { sinf(bz), sinf(a) * cosf(bz), -cosf(a) * cosf(bz) }, u[3] = { -d[2], 0, d[0] }, ul = sqrtf(u[0] * u[0] + u[2] * u[2]);
    if (ul < 1e-3f) { u[0] = 1; u[2] = 0; ul = 1; } u[0] /= ul; u[2] /= ul;
    float v[3] = { d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0] }, c[3] = { px + d[0] * len / 2, py + d[1] * len / 2, pz + d[2] * len / 2 };
    obb(c, u, v, d, hw, hw, len / 2, r, g, b, em);
    if (endp) { endp[0] = px + d[0] * len; endp[1] = py + d[1] * len; endp[2] = pz + d[2] * len; }
}
static void P_sph(float cx, float cy, float cz, float rx, float ry, float rz, int r, int g, int b, int em) {
    enum { LA = 4, LO = 6 }; float pt[LA + 1][LO + 1][3];
    for (int i = 0; i <= LA; i++) for (int j = 0; j <= LO; j++) { float th = PI * i / LA, ph = 2 * PI * j / LO; pt[i][j][0] = cx + rx * sinf(th) * cosf(ph); pt[i][j][1] = cy + ry * sinf(th) * sinf(ph); pt[i][j][2] = cz + rz * cosf(th); }
    for (int i = 0; i < LA; i++) for (int j = 0; j < LO; j++) {
        float m[3]; for (int k = 0; k < 3; k++) m[k] = (pt[i][j][k] + pt[i + 1][j + 1][k]) * .5f;
        float n[3] = { (m[0] - cx) / (rx * rx), (m[1] - cy) / (ry * ry), (m[2] - cz) / (rz * rz) }, l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-6f; n[0] /= l; n[1] /= l; n[2] /= l;
        addTri(pt[i][j], pt[i][j + 1], pt[i + 1][j + 1], n, r, g, b, em); addTri(pt[i][j], pt[i + 1][j + 1], pt[i + 1][j], n, r, g, b, em); }
}
static void P_cone(float cx, float cy, float cz, float rad, float h, float dx, float dy, float dz, int r, int g, int b, int em) {
    float l = sqrtf(dx * dx + dy * dy + dz * dz) + 1e-6f, d[3] = { dx / l, dy / l, dz / l }, u[3] = { -d[2], 0, d[0] }, ul = sqrtf(u[0] * u[0] + u[2] * u[2]);
    if (ul < 1e-3f) { u[0] = 1; u[2] = 0; ul = 1; } u[0] /= ul; u[2] /= ul;
    float v[3] = { d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0] }, ap[3] = { cx + d[0] * h, cy + d[1] * h, cz + d[2] * h }, bp[4][3];
    for (int k = 0; k < 4; k++) { float s = (k & 1) ? (k == 1 ? 1.f : -1.f) : 0.f, c2 = (k & 1) ? 0.f : (k == 0 ? 1.f : -1.f); for (int a = 0; a < 3; a++) bp[k][a] = (a == 0 ? cx : (a == 1 ? cy : cz)) + rad * (s * u[a] + c2 * v[a]); }
    for (int k = 0; k < 4; k++) { int k2 = (k + 1) & 3; float mid[3], n[3]; for (int a = 0; a < 3; a++) mid[a] = (bp[k][a] + bp[k2][a]) * .5f - (a == 0 ? cx : (a == 1 ? cy : cz));
        float ml = sqrtf(mid[0] * mid[0] + mid[1] * mid[1] + mid[2] * mid[2]) + 1e-6f; for (int a = 0; a < 3; a++) n[a] = mid[a] / ml * h + d[a] * rad; float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-6f; n[0] /= nl; n[1] /= nl; n[2] /= nl;
        addTri(bp[k], bp[k2], ap, n, r, g, b, em); }
}
// ---------------- monsters
static void mLurker(float an) {
    float s1 = sinf(an);
    P_box(0, 0, 1.15f, .26f, .14f, .42f, 30, 20, 46, 0); P_box(0, 0, .72f, .22f, .12f, .12f, 22, 14, 34, 0);
    P_limb(-.12f, 0, .65f, .72f, .075f, .55f * s1, 0, 20, 12, 30, 0, 0); P_limb(.12f, 0, .65f, .72f, .075f, -.55f * s1, 0, 20, 12, 30, 0, 0);
    P_limb(-.33f, 0, 1.5f, 1.0f, .065f, 1.25f + .15f * sinf(an * 1.3f), -.12f, 34, 22, 52, 0, 0); P_limb(.33f, 0, 1.5f, 1.0f, .065f, 1.25f + .15f * sinf(an * 1.3f + 1), .12f, 34, 22, 52, 0, 0);
    P_sph(0, .04f, 1.84f, .2f, .22f, .25f, 24, 14, 38, 0);
    P_box(-.085f, .21f, 1.88f, .05f, .02f, .028f, 255, 255, 255, 1); P_box(.085f, .21f, 1.88f, .05f, .02f, .028f, 255, 255, 255, 1);
    for (int i = 0; i < 5; i++) P_cone(-.09f + i * .045f, .21f, 1.73f, .016f, .06f, 0, 0, -1, 240, 240, 235, 1);
    P_cone(-.3f, 0, 1.62f, .07f, .3f, -.3f, 0, 1, 50, 30, 70, 0); P_cone(.3f, 0, 1.62f, .07f, .3f, .3f, 0, 1, 50, 30, 70, 0);
}
static void mSkitter(float an) {
    P_sph(0, 0, .36f, .36f, .5f, .24f, 66, 38, 26, 0); P_sph(0, -.55f, .42f, .34f, .38f, .3f, 52, 28, 20, 0); P_sph(0, .5f, .34f, .18f, .2f, .16f, 74, 42, 30, 0);
    P_sph(-.07f, .66f, .4f, .035f, .035f, .035f, 255, 40, 40, 1); P_sph(.07f, .66f, .4f, .035f, .035f, .035f, 255, 40, 40, 1); P_sph(-.04f, .67f, .47f, .03f, .03f, .03f, 255, 40, 40, 1); P_sph(.04f, .67f, .47f, .03f, .03f, .03f, 255, 40, 40, 1);
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) { float e[3], a = sinf(an * 2 + i * 1.3f + (s > 0 ? 1.6f : 0)) * .4f;
        P_limb(s * .28f, .38f - i * .25f, .4f, .5f, .04f, a, s * 1.05f, 40, 22, 16, 0, e); P_limb(e[0], e[1], e[2], .55f, .035f, a * .5f, s * .22f, 34, 18, 12, 0, 0); }
}
static void mWhisper(float an) {
    P_box(0, 0, .3f, .28f, .2f, .3f, 40, 42, 70, 0); P_box(0, 0, .85f, .24f, .17f, .27f, 46, 48, 80, 0); P_box(0, 0, 1.3f, .2f, .15f, .2f, 52, 54, 90, 0); P_box(0, 0, 1.58f, .32f, .12f, .08f, 52, 54, 90, 0);
    P_sph(0, 0, 1.84f, .17f, .19f, .2f, 212, 218, 238, 0); P_cone(0, -.02f, 1.95f, .22f, .35f, 0, -.2f, 1, 28, 28, 48, 0);
    P_box(-.065f, .17f, 1.86f, .03f, .015f, .05f, 5, 5, 8, 0); P_box(.065f, .17f, 1.86f, .03f, .015f, .05f, 5, 5, 8, 0);
    P_limb(-.34f, 0, 1.55f, .9f, .05f, .2f + .1f * sinf(an), -.18f, 212, 218, 238, 0, 0); P_limb(.34f, 0, 1.55f, .9f, .05f, .2f + .1f * sinf(an + 2), .18f, 212, 218, 238, 0, 0);
}
static void mEye(float an) {
    P_sph(0, 0, 1.4f, .9f, .9f, .9f, 238, 238, 240, 0); P_sph(0, .78f, 1.4f, .4f, .16f, .4f, 190, 20, 20, 1); P_sph(0, .9f, 1.4f, .17f, .08f, .17f, 4, 4, 6, 0);
    for (int i = 0; i < 6; i++) { float a = i * 1.047f; P_limb(cosf(a) * .5f, sinf(a) * .5f, .7f, .95f, .05f, .35f * sinf(an + i), 0, 96, 22, 34, 0, 0); }
}
static void mStill(void) {
    P_box(0, 0, .45f, .3f, .22f, .45f, 142, 142, 152, 0); P_box(0, 0, 1.15f, .26f, .15f, .36f, 150, 150, 160, 0); P_sph(0, .02f, 1.7f, .17f, .19f, .2f, 158, 158, 168, 0);
    float e[3]; P_limb(-.3f, 0, 1.4f, .38f, .06f, 2.4f, -.35f, 146, 146, 156, 0, e); P_limb(e[0], e[1], e[2], .32f, .055f, 3.0f, .5f, 146, 146, 156, 0, 0);
    P_limb(.3f, 0, 1.4f, .38f, .06f, 2.4f, .35f, 146, 146, 156, 0, e); P_limb(e[0], e[1], e[2], .32f, .055f, 3.0f, -.5f, 146, 146, 156, 0, 0);
    P_box(0, 0, .04f, .4f, .3f, .04f, 110, 110, 120, 0);
}
static void mBat(float an) {
    P_sph(0, 0, 0, .08f, .12f, .07f, 44, 32, 56, 0); P_sph(0, .1f, .03f, .06f, .06f, .05f, 54, 40, 66, 0); P_box(-.025f, .15f, .04f, .012f, .01f, .012f, 255, 40, 40, 1); P_box(.025f, .15f, .04f, .012f, .01f, .012f, 255, 40, 40, 1);
    float w = .2f + .9f * sinf(an); P_limb(-.06f, 0, 0, .42f, .018f, 0, -w - .6f, 34, 26, 44, 0, 0); P_limb(.06f, 0, 0, .42f, .018f, 0, w + .6f, 34, 26, 44, 0, 0);
}
static void mBoss(int bn, float an) {
    static const int BC[5][3] = { {20,20,28}, {64,42,96}, {42,92,44}, {36,88,118}, {16,8,28} }; const int *c = BC[bn % 5]; float s = sinf(an);
    P_box(0, 0, 1.3f, .4f, .22f, .56f, c[0], c[1], c[2], 0); P_box(0, 0, .72f, .3f, .2f, .16f, c[0] * 3 / 4, c[1] * 3 / 4, c[2] * 3 / 4, 0);
    P_limb(-.18f, 0, .7f, .75f, .1f, .35f * s, 0, c[0] * 3 / 4, c[1] * 3 / 4, c[2] * 3 / 4, 0, 0); P_limb(.18f, 0, .7f, .75f, .1f, -.35f * s, 0, c[0] * 3 / 4, c[1] * 3 / 4, c[2] * 3 / 4, 0, 0);
    P_limb(-.5f, 0, 1.7f, 1.1f, .09f, 1.0f + .25f * s, -.3f, c[0] + 14, c[1] + 14, c[2] + 14, 0, 0); P_limb(.5f, 0, 1.7f, 1.1f, .09f, 1.0f - .25f * s, .3f, c[0] + 14, c[1] + 14, c[2] + 14, 0, 0);
    P_sph(0, .02f, 2.15f, .3f, .3f, .34f, c[0] + 30, c[1] + 30, c[2] + 30, 0);
    P_box(-.12f, .27f, 2.2f, .07f, .02f, .035f, 255, 230, 90, 1); P_box(.12f, .27f, 2.2f, .07f, .02f, .035f, 255, 230, 90, 1); P_box(0, .29f, 2.03f, .15f, .015f, .02f, 0, 0, 0, 0);
    switch (bn % 5) {
        case 0: P_box(0, .21f, 1.45f, .17f, .02f, .38f, 240, 240, 240, 0); P_cone(-.09f, .24f, 1.82f, .07f, .15f, -1, 0, 0, 200, 30, 40, 0); P_cone(.09f, .24f, 1.82f, .07f, .15f, 1, 0, 0, 200, 30, 40, 0); P_box(0, 0, 2.6f, .22f, .22f, .2f, 8, 8, 10, 0); P_box(0, 0, 2.42f, .36f, .36f, .02f, 8, 8, 10, 0); break;
        case 1: P_box(0, 0, .5f, .46f, .3f, .5f, 70, 46, 104, 0); for (int k = 0; k < 4; k++) P_box(cosf(an * 1.5f + k * 1.57f) * .95f, sinf(an * 1.5f + k * 1.57f) * .95f, 1.6f + .2f * sinf(an + k), .17f, .05f, .22f, 150 + k * 25, 60 + k * 20, 50, 0); P_sph(-.13f, .3f, 2.2f, .1f, .02f, .1f, 240, 240, 250, 1); P_sph(.13f, .3f, 2.2f, .1f, .02f, .1f, 240, 240, 250, 1); break;
        case 2: for (int k = 0; k < 6; k++) P_limb(cosf(k * 1.05f) * .3f, sinf(k * 1.05f) * .2f, 1.0f, 1.0f, .06f, .5f * sinf(an + k), cosf(k * 2.1f) * .9f, 30, 110, 40, 0, 0); for (int k = 0; k < 8; k++) P_cone(cosf(k * .785f) * .26f, sinf(k * .785f) * .26f, 2.38f, .09f, .3f, cosf(k * .785f), sinf(k * .785f), .8f, 220, 60 + k * 10, 110, 0); break;
        case 3: for (int k = 0; k < 5; k++) P_cone((k - 2) * .13f, 0, 2.42f, .06f, .26f, 0, 0, 1, 240, 200, 70, 1); for (int k = 0; k < 4; k++) P_limb(-.4f + k * .27f, 0, 1.0f, .9f, .04f, .3f * sinf(an + k), 0, 30, 70, 40, 0, 0); P_box(-.5f, .05f, .9f + fmodf(an * 2, 1.f) * -.3f, .03f, .03f, .06f, 120, 190, 255, 1); break;
        default: P_cone(-.2f, 0, 2.4f, .09f, .5f, -.5f, 0, .85f, 150, 60, 220, 1); P_cone(.2f, 0, 2.4f, .09f, .5f, .5f, 0, .85f, 150, 60, 220, 1); P_box(0, -.3f, 1.2f, .55f, .03f, .85f, 70, 20, 110, 0);
                for (int k = 0; k < 3; k++) P_sph(cosf(an * 1.2f + k * 2.1f) * 1.0f, sinf(an * 1.2f + k * 2.1f) * 1.0f, 1.5f + .3f * sinf(an + k), .12f, .12f, .12f, 190, 90, 255, 1); break;
    }
}
static void mDimmer(float an) {
    float s1 = sinf(an);
    P_box(0, 0, 1.3f, .12f, .08f, .5f, 46, 46, 64, 0); P_limb(-.1f, 0, .85f, .85f, .035f, .35f * s1, 0, 40, 40, 58, 0, 0); P_limb(.1f, 0, .85f, .85f, .035f, -.35f * s1, 0, 40, 40, 58, 0, 0);
    P_limb(-.17f, 0, 1.7f, 1.3f, .03f, 1.1f + .2f * sinf(an * 1.4f), -.1f, 52, 52, 74, 0, 0); P_limb(.17f, 0, 1.7f, 1.3f, .03f, 1.1f + .2f * sinf(an * 1.4f + 1), .1f, 52, 52, 74, 0, 0);
    P_box(0, 0, 2.05f, .04f, .04f, .2f, 52, 52, 74, 0); P_sph(0, .03f, 2.4f, .14f, .17f, .24f, 70, 70, 96, 0);
    P_box(-.06f, .15f, 2.44f, .035f, .015f, .03f, 220, 240, 255, 1); P_box(.06f, .15f, 2.44f, .035f, .015f, .03f, 220, 240, 255, 1); P_box(0, .16f, 2.3f, .06f, .012f, .018f, 200, 230, 255, 1);
}
static void mChoir(float an) {
    P_box(0, 0, .5f, .26f, .2f, .5f, 204, 204, 236, 0); P_box(0, 0, 1.2f, .22f, .16f, .26f, 216, 216, 244, 0); P_sph(0, 0, 1.62f, .15f, .17f, .19f, 236, 236, 248, 0);
    P_box(0, .16f, 1.56f, .05f, .012f, .07f, 6, 6, 12, 0); P_box(-.06f, .15f, 1.68f, .025f, .012f, .02f, 6, 6, 12, 0); P_box(.06f, .15f, 1.68f, .025f, .012f, .02f, 6, 6, 12, 0);
    for (int k = 0; k < 6; k++) { float a = an + k * 1.047f; P_box(cosf(a) * .24f, sinf(a) * .24f, 1.95f, .035f, .035f, .02f, 255, 224, 120, 1); }
    P_limb(-.26f, 0, 1.35f, .6f, .045f, .4f * sinf(an), -.9f, 216, 216, 244, 0, 0); P_limb(.26f, 0, 1.35f, .6f, .045f, -.4f * sinf(an), .9f, 216, 216, 244, 0, 0);
}
static void mBurrower(float hg, float an) {
    static const int C[2][3] = { {170,100,110}, {130,70,90} };
    for (int i = 0; i < 6; i++) { float r = .52f - i * .045f; const int *c = C[i & 1]; P_sph(sinf(an + i) * .04f, 0, (.18f + i * .3f) * hg, r, r, .22f, c[0], c[1], c[2], 0); }
    for (int k = 0; k < 8; k++) { float a = k * .785f; P_cone(cosf(a) * .3f, sinf(a) * .3f, (.18f + 5 * .3f) * hg + .1f, .06f, .3f, cosf(a) * .4f, sinf(a) * .4f, 1, 245, 245, 230, 1); }
    for (int k = 0; k < 5; k++) P_box(cosf(k * 1.26f) * .8f, sinf(k * 1.26f) * .8f, .05f + .1f * hg, .07f, .07f, .05f, 100, 70, 50, 0);
}
static void mMetro(float swing) {
    P_box(0, 0, .95f, .26f, .18f, .46f, 190, 150, 70, 0); P_box(0, 0, 1.55f, .2f, .2f, .17f, 200, 160, 78, 0); P_box(-.08f, .2f, 1.58f, .045f, .02f, .045f, 255, 60, 50, 1); P_box(.08f, .2f, 1.58f, .045f, .02f, .045f, 255, 60, 50, 1);
    P_sph(0, .18f, 1.0f, .15f, .03f, .15f, 250, 248, 235, 1); P_box(0, .21f, 1.0f, .012f, .006f, .12f, 20, 20, 20, 0); P_box(.03f, .21f, 1.03f, .1f, .006f, .012f, 20, 20, 20, 0);
    P_limb(-.1f, 0, .5f, .5f, .06f, 0, 0, 170, 130, 60, 0, 0); P_limb(.1f, 0, .5f, .5f, .06f, 0, 0, 170, 130, 60, 0, 0);
    float e[3]; P_limb(0, .22f, .8f, .75f, .02f, swing, 0, 120, 90, 40, 0, e); P_sph(e[0], e[1], e[2], .09f, .09f, .09f, 255, 215, 90, 1); P_box(0, -.2f, 1.1f, .05f, .03f, .1f, 150, 110, 50, 0);
}
// ---------------- props + pickups
static void mChandelier(float an) {
    P_box(0, 0, .22f, .015f, .015f, .2f, 90, 80, 60, 0); P_sph(0, 0, 0, .09f, .09f, .07f, 200, 160, 70, 0);
    for (int k = 0; k < 5; k++) { float a = k * 1.257f + an * .05f; P_limb(cosf(a) * .05f, sinf(a) * .05f, 0, .22f, .012f, 0, 1.2f, 200, 160, 70, 0, 0); P_box(cosf(a) * .22f, sinf(a) * .22f, .02f, .04f, .04f, .06f, 255, 224, 150, 1); }
}
static void mVase(int kind) {
    if (kind == 0) { P_sph(0, 0, .2f, .13f, .13f, .2f, 80, 112, 160, 0); P_box(0, 0, .42f, .05f, .05f, .05f, 70, 100, 150, 0); for (int k = 0; k < 4; k++) P_cone(0, 0, .46f, .05f, .3f, cosf(k * 1.57f) * .6f, sinf(k * 1.57f) * .6f, 1, 50, 140, 60, 0); }
    else if (kind == 1) { P_box(0, 0, .55f, .02f, .02f, .55f, 60, 50, 40, 0); P_sph(0, 0, 1.15f, .1f, .1f, .1f, 255, 220, 150, 1); P_box(0, 0, .03f, .12f, .12f, .03f, 60, 50, 40, 0); }
    else { P_box(0, 0, .4f, .42f, .26f, .03f, 110, 76, 46, 0); for (int k = 0; k < 4; k++) P_box(((k & 1) ? .38f : -.38f), ((k & 2) ? .22f : -.22f), .2f, .03f, .03f, .2f, 90, 60, 36, 0); P_sph(0, 0, .52f, .1f, .1f, .12f, 120, 150, 90, 0); }
}
static void mPickup(int type, float an) {
    if (type == 0) { P_box(0, 0, .16f, .11f, .018f, .11f, 255, 210, 60, 1); P_box(0, 0, .16f, .075f, .02f, .075f, 230, 170, 30, 0); }
    else if (type == 1) { P_box(0, 0, .15f, .12f, .12f, .1f, 238, 238, 240, 0); P_box(0, .125f, .15f, .05f, .01f, .075f, 220, 30, 40, 0); P_box(0, .125f, .15f, .075f, .01f, .05f, 220, 30, 40, 0); }
    else if (type == 2) { P_cone(0, 0, .16f, .09f, .12f, 0, 0, 1, 90, 230, 255, 1); P_cone(0, 0, .16f, .09f, .12f, 0, 0, -1, 40, 160, 230, 1); }
    else { P_box(0, 0, .09f, .16f, .08f, .05f, 255, 215, 70, 1); P_box(0, 0, .15f, .12f, .05f, .02f, 255, 240, 140, 1); }
}
static void mLeech(float an, float sz) {
    if (sz < .3f) sz = .3f;
    for (int i = 0; i < 5; i++) { float r = (.27f - i * .03f) * sz; P_sph(0, -.5f + i * .28f * sz, .5f + .08f * sinf(an * 2 + i), r, r * 1.1f, r, i & 1 ? 128 : 100, i & 1 ? 56 : 44, i & 1 ? 112 : 92, 0); }
    P_sph(0, .95f * sz - .1f, .5f, .22f * sz, .2f * sz, .2f * sz, 150, 70, 130, 0); for (int k = 0; k < 6; k++) { float a = k * 1.047f; P_cone(cosf(a) * .15f * sz, .98f * sz - .1f, .5f + sinf(a) * .15f * sz, .03f, .16f, 0, 1, 0, 245, 245, 235, 1); }
}
static void mPuppet(float an, int di) {
    float s1 = sinf(an), aL = .35f, aR = .35f, bL = -.25f, bR = .25f;
    if (di == 0) { aL = aR = 2.8f; } else if (di == 1) { aL = aR = 0.f; } else if (di == 2) { aL = .9f; bL = -1.5f; } else if (di == 3) { aR = .9f; bR = 1.5f; }
    P_box(0, 0, 1.2f, .2f, .12f, .36f, 150, 92, 72, 0); P_sph(0, 0, 1.85f, .17f, .17f, .19f, 214, 190, 160, 0); P_box(-.06f, .15f, 1.88f, .03f, .012f, .03f, 20, 20, 20, 0); P_box(.06f, .15f, 1.88f, .03f, .012f, .03f, 20, 20, 20, 0);
    P_limb(-.24f, 0, 1.5f, .75f, .05f, aL, bL, 120, 76, 60, 0, 0); P_limb(.24f, 0, 1.5f, .75f, .05f, aR, bR, 120, 76, 60, 0, 0);
    P_limb(-.1f, 0, .85f, .8f, .06f, .3f * s1, 0, 96, 60, 48, 0, 0); P_limb(.1f, 0, .85f, .8f, .06f, -.3f * s1, 0, 96, 60, 48, 0, 0);
    P_box(0, 0, 3.1f, .42f, .03f, .03f, 120, 100, 70, 0); P_box(0, 0, 3.1f, .03f, .3f, .03f, 120, 100, 70, 0);
    P_box(0, 0, 2.5f, .005f, .005f, .6f, 220, 220, 210, 1); P_box(-.24f, 0, 2.25f, .005f, .005f, .85f, 220, 220, 210, 1); P_box(.24f, 0, 2.25f, .005f, .005f, .85f, 220, 220, 210, 1);
}
static void mBell(float swing) {
    P_box(-.55f, 0, .6f, .05f, .05f, .6f, 90, 64, 40, 0); P_box(.55f, 0, .6f, .05f, .05f, .6f, 90, 64, 40, 0); P_box(0, 0, 1.25f, .6f, .06f, .05f, 100, 72, 44, 0);
    float e[3]; P_limb(0, 0, 1.2f, .3f, .03f, swing, 0, 80, 70, 50, 0, e);
    P_sph(e[0], e[1], e[2] - .22f, .3f, .3f, .3f, 214, 170, 70, 0); P_box(e[0], e[1], e[2] - .5f, .34f, .34f, .04f, 190, 150, 60, 0); P_sph(e[0], e[1] + sinf(swing * 3) * .1f, e[2] - .52f, .07f, .07f, .07f, 120, 100, 60, 0);
}
static void mAngler(float an) {
    P_sph(0, 0, .9f, .5f, .9f, .45f, 34, 84, 104, 0); P_cone(0, -.8f, .9f, .3f, .7f, 0, -1, 0, 30, 70, 90, 0); P_box(0, -.2f, 1.4f, .02f, .35f, .12f, 50, 100, 120, 0);
    for (int i = 0; i < 7; i++) { P_cone(-.36f + i * .12f, .8f, .72f, .035f, .2f, 0, .5f, -1, 245, 245, 235, 1); P_cone(-.36f + i * .12f, .8f, .5f, .035f, .2f, 0, .5f, 1, 245, 245, 235, 1); }
    P_sph(-.3f, .55f, 1.15f, .09f, .09f, .09f, 245, 245, 200, 1); P_sph(.3f, .55f, 1.15f, .09f, .09f, .09f, 245, 245, 200, 1);
    float e[3]; P_limb(0, .5f, 1.3f, .8f, .02f, 1.2f + .1f * sinf(an), 0, 60, 90, 100, 0, e); P_sph(e[0], e[1], e[2], .14f, .14f, .14f, 130, 255, 210, 1);
}
static void mClock(void) {
    P_box(0, 0, .9f, .2f, .14f, .9f, 92, 62, 38, 0); P_sph(0, .15f, 1.5f, .12f, .03f, .12f, 240, 236, 216, 1); float e[3]; P_limb(0, .15f, 1.15f, .5f, .012f, sinf(fr * .1f) * .35f, 0, 200, 170, 80, 0, e); P_sph(e[0], e[1], e[2], .06f, .06f, .06f, 230, 190, 70, 1);
}
static void mArmchair(void) {
    P_box(0, 0, .28f, .3f, .3f, .08f, 124, 44, 54, 0); P_box(0, -.26f, .55f, .3f, .05f, .32f, 116, 40, 50, 0); P_box(-.3f, 0, .4f, .05f, .28f, .14f, 110, 38, 48, 0); P_box(.3f, 0, .4f, .05f, .28f, .14f, 110, 38, 48, 0);
    P_box(-.25f, -.25f, .1f, .03f, .03f, .1f, 70, 44, 30, 0); P_box(.25f, -.25f, .1f, .03f, .03f, .1f, 70, 44, 30, 0); P_box(-.25f, .25f, .1f, .03f, .03f, .1f, 70, 44, 30, 0); P_box(.25f, .25f, .1f, .03f, .03f, .1f, 70, 44, 30, 0);
}
static void mBust(void) { P_box(0, 0, .35f, .13f, .13f, .35f, 156, 156, 162, 0); P_sph(0, 0, .86f, .14f, .16f, .18f, 196, 196, 202, 0); P_box(0, .15f, .84f, .02f, .03f, .04f, 170, 170, 176, 0); }
static void mCandelabra(void) {
    P_box(0, 0, .03f, .1f, .1f, .03f, 160, 130, 60, 0); P_box(0, 0, .5f, .025f, .025f, .5f, 170, 140, 64, 0);
    for (int k = -1; k <= 1; k++) { float e[3]; P_limb(0, 0, .95f, .22f, .015f, 0, k * 1.0f, 170, 140, 64, 0, e); P_sph(e[0], e[1], e[2] + .05f, .035f, .035f, .06f, 255, 200, 110, 1); }
}
static void mProp(int kind) { switch (kind) { case 0: case 1: case 2: mVase(kind); break; case 4: mClock(); break; case 5: mArmchair(); break; case 6: mBust(); break; default: mCandelabra(); break; } }
// ---------------- projection + painter's-algorithm rasterizer (depth-tested against wall columns)
static int cmpPJ(const void *a, const void *b) { float ka = ((const Proj *)a)->key, kb = ((const Proj *)b)->key; return ka < kb ? 1 : (ka > kb ? -1 : 0); }
static void rasterTri(const Proj *p, const float *zx) {
    float minx = p->sx[0], maxx = minx, miny = p->sy[0], maxy = miny;
    for (int k = 1; k < 3; k++) { if (p->sx[k] < minx) minx = p->sx[k]; if (p->sx[k] > maxx) maxx = p->sx[k]; if (p->sy[k] < miny) miny = p->sy[k]; if (p->sy[k] > maxy) maxy = p->sy[k]; }
    int x0 = minx < 0 ? 0 : (int)minx, x1 = maxx > 399 ? 399 : (int)maxx, y0 = miny < 0 ? 0 : (int)miny, y1 = maxy > 239 ? 239 : (int)maxy; if (x0 > x1 || y0 > y1) return;
    float area = (p->sx[1] - p->sx[0]) * (p->sy[2] - p->sy[0]) - (p->sx[2] - p->sx[0]) * (p->sy[1] - p->sy[0]); if (fabsf(area) < .3f) return; float ia = 1.f / area;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float fx = x + .5f, fy = y + .5f, w0 = ((p->sx[1] - fx) * (p->sy[2] - fy) - (p->sx[2] - fx) * (p->sy[1] - fy)) * ia, w1 = ((p->sx[2] - fx) * (p->sy[0] - fy) - (p->sx[0] - fx) * (p->sy[2] - fy)) * ia, w2 = 1.f - w0 - w1;
        if (w0 < -.001f || w1 < -.001f || w2 < -.001f) continue; if (w0 * p->tz[0] + w1 * p->tz[1] + w2 * p->tz[2] >= zx[x]) continue; pxl(x, y, p->c[0], p->c[1], p->c[2]); }
}
static void flushModels(int hor, float camz, float ambK_, float fogK_, const float *zx) {
    float dx = cosf(pa), dy = sinf(pa), plx = -dy * .66f, ply = dx * .66f, inv = 1.f / (plx * dy - dx * ply), L[3] = { .38f, -.45f, .81f }; int np = 0;
    for (int i = 0; i < ntr; i++) { const Tri *t = &TR[i]; Proj *q = &PJ[np]; bool ok = true; float cxm = 0, cym = 0, czm = 0;
        for (int k = 0; k < 3; k++) { float rx = t->v[k][0] - px_, ry = t->v[k][1] - py_, tX = inv * (dy * rx - dx * ry), tY = inv * (-ply * rx + plx * ry); if (tY < .3f) { ok = false; break; }
            q->sx[k] = 200.f * (1 + tX / tY); q->sy[k] = hor - (t->v[k][2] - camz) * 240.f / tY; q->tz[k] = tY; cxm += t->v[k][0]; cym += t->v[k][1]; czm += t->v[k][2]; }
        if (!ok) continue; cxm = cxm / 3 - px_; cym = cym / 3 - py_; czm = czm / 3 - camz; if (t->n[0] * cxm + t->n[1] * cym + t->n[2] * czm > 0) continue;
        q->key = (q->tz[0] + q->tz[1] + q->tz[2]) / 3; float m;
        if (t->em) m = 1.f; else { float nd = t->n[0] * L[0] + t->n[1] * L[1] + t->n[2] * L[2]; if (nd < 0) nd = 0; m = (.5f + .5f * nd) * (.62f + .38f * ambK_) / (1 + q->key * q->key * fogK_ * .35f); }
        for (int k = 0; k < 3; k++) { int v = (int)(t->c[k] * m * t->br); q->c[k] = (uint8_t)(v > 255 ? 255 : v); } np++; }
    qsort(PJ, np, sizeof(Proj), cmpPJ);
    for (int i = 0; i < np; i++) rasterTri(&PJ[i], zx);
    ntr = 0;
}
