#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>

using namespace std;

static const int W = 1280;
static const int H = 720;
static const float PI = 3.14159265f;
static const float HZ = 322.0f;

struct Col { float r, g, b; };

static Col mk(float r, float g, float b) { Col c; c.r = r; c.g = g; c.b = b; return c; }
static Col mixc(const Col& a, const Col& b, float k) { return mk(a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k); }
static Col scl(const Col& a, float k) { return mk(a.r * k, a.g * k, a.b * k); }
static Col addc(const Col& a, const Col& b) { return mk(a.r + b.r, a.g + b.g, a.b + b.b); }
static Col mulc(const Col& a, const Col& b) { return mk(a.r * b.r, a.g * b.g, a.b * b.b); }
static float cl01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float lerp1(float a, float b, float k) { return a + (b - a) * cl01(k); }
static float smooth01(float edge0, float edge1, float x) {
    float t = cl01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}
static float rnd() { return (float)rand() / (float)RAND_MAX; }
static float rnd(float a, float b) { return a + (b - a) * rnd(); }
static float noise1(float x) { float v = sin(x * 12.9898f) * 43758.5453f; return v - floor(v); }
static void setc(const Col& c, float a) { glColor4f(c.r, c.g, c.b, a); }
static void vtx(const Col& c, float a, float x, float y) { glColor4f(c.r, c.g, c.b, a); glVertex2f(x, y); }
static void blendNorm() { glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
static void blendAdd() { glBlendFunc(GL_SRC_ALPHA, GL_ONE); }

enum { TOP, MID, BOT, SEA1, SEA2, SAND, WET, SUNC, GLOW, CLOUD, FOAM, TINT, NCOL };
enum { SX, SY, SR, STARS, BIRD, LAMP, REFL, CRATER, NFLT };

struct Pal { Col c[NCOL]; float f[NFLT]; };

static void pf(Pal& p, float a, float b, float c, float d, float e, float f, float g, float h)
{
    p.f[SX] = a; p.f[SY] = b; p.f[SR] = c; p.f[STARS] = d;
    p.f[BIRD] = e; p.f[LAMP] = f; p.f[REFL] = g; p.f[CRATER] = h;
}

static Pal makePal(int m)
{
    Pal p;
    if (m == 1) { // Day
        p.c[TOP] = mk(0.18f, 0.36f, 0.75f);
        p.c[MID] = mk(0.96f, 0.58f, 0.42f);
        p.c[BOT] = mk(1.00f, 0.82f, 0.50f);
        p.c[SEA1] = mk(0.85f, 0.62f, 0.50f);
        p.c[SEA2] = mk(0.04f, 0.38f, 0.52f);
        p.c[SAND] = mk(0.93f, 0.82f, 0.60f);
        p.c[WET] = mk(0.72f, 0.60f, 0.42f);
        p.c[SUNC] = mk(1.00f, 0.90f, 0.55f);
        p.c[GLOW] = mk(1.00f, 0.55f, 0.20f);
        p.c[CLOUD] = mk(1.00f, 0.85f, 0.78f);
        p.c[FOAM] = mk(1.00f, 1.00f, 1.00f);
        p.c[TINT] = mk(1.00f, 0.90f, 0.80f);
        pf(p, 880, 520, 42, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f); // sun higher
    } else if (m == 2) { // Night / Moon only
        p.c[TOP] = mk(0.01f, 0.02f, 0.09f);
        p.c[MID] = mk(0.04f, 0.07f, 0.22f);
        p.c[BOT] = mk(0.10f, 0.17f, 0.38f);
        p.c[SEA1] = mk(0.08f, 0.16f, 0.33f);
        p.c[SEA2] = mk(0.01f, 0.04f, 0.12f);
        p.c[SAND] = mk(0.22f, 0.23f, 0.33f);
        p.c[WET] = mk(0.12f, 0.13f, 0.20f);
        p.c[SUNC] = mk(0.95f, 0.96f, 0.88f);
        p.c[GLOW] = mk(0.50f, 0.62f, 0.98f);
        p.c[CLOUD] = mk(0.25f, 0.30f, 0.50f);
        p.c[FOAM] = mk(0.80f, 0.88f, 1.00f);
        p.c[TINT] = mk(0.35f, 0.42f, 0.70f);
        pf(p, 380, 555, 38, 1.0f, 0.0f, 1.0f, 0.85f, 1.0f);
    } else { // Sunset
        p.c[TOP] = mk(0.22f, 0.28f, 0.60f);
        p.c[MID] = mk(0.92f, 0.55f, 0.62f);
        p.c[BOT] = mk(1.00f, 0.78f, 0.50f);
        p.c[SEA1] = mk(0.90f, 0.65f, 0.60f);
        p.c[SEA2] = mk(0.08f, 0.33f, 0.50f);
        p.c[SAND] = mk(0.90f, 0.72f, 0.58f);
        p.c[WET] = mk(0.65f, 0.50f, 0.42f);
        p.c[SUNC] = mk(1.00f, 0.82f, 0.50f);
        p.c[GLOW] = mk(1.00f, 0.60f, 0.35f);
        p.c[CLOUD] = mk(1.00f, 0.75f, 0.78f);
        p.c[FOAM] = mk(1.00f, 0.98f, 0.95f);
        p.c[TINT] = mk(1.00f, 0.82f, 0.78f);
        pf(p, 300, 326, 44, 0.18f, 1.0f, 0.25f, 0.95f, 0.0f);
    }
    return p;
}

static Pal mixPal(const Pal& a, const Pal& b, float k)
{
    Pal p;
    k = cl01(k);
    for (int i = 0; i < NCOL; i++) p.c[i] = mixc(a.c[i], b.c[i], k);
    for (int i = 0; i < NFLT; i++) p.f[i] = a.f[i] + (b.f[i] - a.f[i]) * k;
    return p;
}

struct Cloud { float x, y, s, v; };
struct Bird { float x, y, v, ph, s; };
struct Star { float x, y, sz, ph, sp; };
struct Part { float x, y, vx, vy, life, mx, size, r, g, b; int type; };
struct Ring { float x, y, r, life; };
struct Shoot { float x, y, vx, vy, life; };
struct RainDrop { float x, y, vx, vy, len; };

struct Dolphin {
    float startX, endX;
    float phase;      // 0..1 progress of current jump
    float jumpTimer;  // when next jump starts
    float interval;
    bool jumping;
};

struct SpeedBoat {
    float x;
    float dir;        // 1 = left to right, -1 = right to left
    bool active;
    bool done;
};

static const int NCL = 8;
static const int NBD = 7;
static const int NST = 170;
static const int NDOT = 260;
static const int NRAIN = 260;

static Cloud clouds[NCL];
static Bird birds[NBD];
static Star stars[NST];
static RainDrop rain[NRAIN];
static float dotx[NDOT], doty[NDOT];
static vector<Part> parts;
static vector<Ring> rings;
static Shoot shoot;
static Pal cur;
static int manualMode = 0;
static bool paused = false;
static float T = 0.0f;

static float sunVis = 1.0f;
static float moonVis = 0.0f;
static float rainAmount = 0.0f;
static float sunCover = 0.0f;
static float starBoost = 0.0f;

static float bigShipX = -220.0f;
static bool bigShipActive = false;

static bool crabShownOnce = false;
static bool crabActive = false;
static float crabX = 520.0f;
static float crabY = 48.0f;
static float crabTimer = 0.0f;
static float crabDir = 1.0f;

// 3 Dolphins
static Dolphin dolphins[3];

// 2 Speed boats (morning only, once)
static SpeedBoat boats[2];

static int winW = W, winH = H;

static const float BASE[6] = { 322, 292, 262, 232, 202, 172 };
static const float AMP[6] = { 2.5f, 4, 6, 8, 11, 14 };
static const float FRQ[6] = { 0.020f, 0.016f, 0.013f, 0.010f, 0.008f, 0.0065f };
static const float SPD[6] = { 0.9f, 1.1f, 1.3f, 1.5f, 1.7f, 1.9f };

static float waveY(int i, float x)
{
    float d = (i % 2 == 0) ? 1.0f : -1.0f;
    float a = AMP[i];
    return BASE[i]
        + a * sin(x * FRQ[i] + T * SPD[i] * d + i * 1.7f)
        + a * 0.45f * sin(x * FRQ[i] * 2.3f - T * SPD[i] * 0.7f * d + i * 0.9f)
        + a * 0.20f * sin(x * FRQ[i] * 4.1f + T * SPD[i] * 1.3f + i);
}

static float shoreY(float x)
{
    return 128.0f + 8.0f * sin(x * 0.008f + 1.0f) + 5.0f * sin(x * 0.021f + 2.0f);
}

static float swashRun(float x)
{
    return 14.0f + 22.0f * (0.5f + 0.5f * sin(T * 0.75f + x * 0.004f)) + 5.0f * sin(x * 0.03f + T * 1.3f);
}

static void glowDisc(float x, float y, float r, const Col& c, float a0, float a1)
{
    glBegin(GL_TRIANGLE_FAN);
    setc(c, a0);
    glVertex2f(x, y);
    setc(c, a1);
    for (int i = 0; i <= 40; i++) {
        float a = 2.0f * PI * i / 40.0f;
        glVertex2f(x + cos(a) * r, y + sin(a) * r);
    }
    glEnd();
}

static void disc(float x, float y, float r, const Col& c, float a)
{
    glowDisc(x, y, r, c, a, a);
}

static void initScene()
{
    T = 0.0f;
    manualMode = 0;
    sunVis = 1.0f;
    moonVis = 0.0f;
    rainAmount = 0.0f;
    sunCover = 0.0f;
    starBoost = 0.0f;

    bigShipX = -220.0f;
    bigShipActive = false;

    crabShownOnce = false;
    crabActive = false;
    crabX = 520.0f;
    crabY = 48.0f;
    crabTimer = 0.0f;
    crabDir = 1.0f;

    // 3 Dolphins - different positions & intervals
    dolphins[0] = { 480.0f, 720.0f, 0.0f, 0.0f, 4.2f, false };
    dolphins[1] = { 680.0f, 980.0f, 0.0f, 1.8f, 5.5f, false };
    dolphins[2] = { 850.0f, 1150.0f, 0.0f, 3.5f, 6.8f, false };

    // 2 Speed boats - morning only, once
    boats[0] = { -180.0f, 1.0f, false, false };
    boats[1] = { W + 200.0f, -1.0f, false, false };

    parts.clear();
    rings.clear();
    shoot.life = 0.0f;

    for (int i = 0; i < NCL; i++) {
        clouds[i].x = rnd(0, W);
        clouds[i].y = rnd(470, 680);
        clouds[i].s = rnd(0.8f, 1.6f);
        clouds[i].v = rnd(7, 22);
    }
    for (int i = 0; i < NBD; i++) {
        birds[i].x = rnd(0, W);
        birds[i].y = rnd(480, 640);
        birds[i].v = rnd(35, 70);
        birds[i].ph = rnd(0, 6.28f);
        birds[i].s = rnd(0.8f, 1.5f);
    }
    for (int i = 0; i < NST; i++) {
        stars[i].x = rnd(0, W);
        stars[i].y = rnd(HZ + 10, H);
        stars[i].sz = rnd(1.3f, 3.4f);
        stars[i].ph = rnd(0, 6.28f);
        stars[i].sp = rnd(1.5f, 4.5f);
    }
    for (int i = 0; i < NDOT; i++) {
        dotx[i] = rnd(0, W);
        doty[i] = rnd(2, 70);
    }
    for (int i = 0; i < NRAIN; i++) {
        rain[i].x = rnd(0, W + 160);
        rain[i].y = rnd(0, H);
        rain[i].vx = -115.0f;
        rain[i].vy = -590.0f;
        rain[i].len = rnd(14.0f, 24.0f);
    }
    cur = makePal(1);
}

static void spawnSplash(float x, float y)
{
    for (int i = 0; i < 48; i++) {
        Part p;
        float a = PI * rnd(0.12f, 0.88f);
        float sp = rnd(110, 330);
        Col c = mixc(cur.c[FOAM], mk(0.6f, 0.85f, 1.0f), rnd() * 0.5f);
        p.x = x + rnd(-6, 6);
        p.y = y;
        p.vx = cos(a) * sp * 0.7f;
        p.vy = sin(a) * sp;
        p.size = rnd(2.0f, 5.5f);
        p.life = p.mx = rnd(0.7f, 1.5f);
        p.type = 1;
        p.r = c.r; p.g = c.g; p.b = c.b;
        parts.push_back(p);
    }
    for (int i = 0; i < 16; i++) {
        Part p;
        Col c = cur.c[FOAM];
        p.x = x + rnd(-14, 14);
        p.y = y + rnd(-4, 4);
        p.vx = rnd(-70, 70);
        p.vy = rnd(-20, 30);
        p.size = rnd(2.0f, 5.0f);
        p.life = p.mx = rnd(1.2f, 2.5f);
        p.type = 0;
        p.r = c.r; p.g = c.g; p.b = c.b;
        parts.push_back(p);
    }
    Ring r;
    r.x = x; r.y = y; r.r = 4.0f; r.life = 1.0f;
    rings.push_back(r);
    r.r = -12.0f;
    rings.push_back(r);
}

static void spawnFoam()
{
    if (parts.size() > 2200) return;
    Col c = cur.c[FOAM];
    for (int k = 0; k < 3; k++) {
        Part p;
        p.x = rnd(0, W);
        p.y = shoreY(p.x) - swashRun(p.x) + rnd(-3, 3);
        p.vx = rnd(-10, 10);
        p.vy = rnd(-6, 8);
        p.size = rnd(1.5f, 3.5f);
        p.life = p.mx = rnd(1.0f, 2.4f);
        p.type = 0;
        p.r = c.r; p.g = c.g; p.b = c.b;
        parts.push_back(p);
    }
    for (int k = 0; k < 2; k++) {
        Part p;
        int i = 4 + rand() % 2;
        p.x = rnd(0, W);
        p.y = waveY(i, p.x) + rnd(-1, 3);
        p.vx = rnd(6, 26) * ((i % 2) ? -1.0f : 1.0f);
        p.vy = rnd(2, 12);
        p.size = rnd(1.0f, 2.4f);
        p.life = p.mx = rnd(0.7f, 1.6f);
        p.type = 0;
        p.r = c.r; p.g = c.g; p.b = c.b;
        parts.push_back(p);
    }
}

static void updateTimeline()
{
    // 64s story cycle:
    // 0..10s  : Day + speed boats + crab
    // 10..22s : Rain starts, sun hidden by clouds
    // 22..30s : Rain eases, sun reappears, big ship
    // 30..42s : Transition to Sunset
    // 42..64s : Night + Moon + 3 dolphins

    float t = fmod(T, 64.0f);

    if (manualMode != 0) {
        cur = mixPal(cur, makePal(manualMode), 0.05f);
        sunVis = lerp1(sunVis, manualMode == 2 ? 0.0f : 1.0f, 0.05f);
        moonVis = lerp1(moonVis, manualMode == 2 ? 1.0f : 0.0f, 0.05f);
        rainAmount = lerp1(rainAmount, 0.0f, 0.05f);
        sunCover = lerp1(sunCover, 0.0f, 0.05f);
        starBoost = lerp1(starBoost, manualMode == 2 ? 1.0f : 0.0f, 0.05f);
        bigShipActive = false;
        return;
    }

    Pal dayPal = makePal(1);
    Pal sunsetPal = makePal(3);
    Pal nightPal = makePal(2);

    if (t < 30.0f) {
        cur = dayPal;
    } else if (t < 42.0f) {
        cur = mixPal(dayPal, sunsetPal, smooth01(30.0f, 42.0f, t));
    } else {
        cur = mixPal(sunsetPal, nightPal, smooth01(42.0f, 50.0f, t));
    }

    // Rain & sun cover: 10s..28s
    float rainIn = smooth01(10.0f, 14.0f, t);
    float rainOut = 1.0f - smooth01(22.0f, 28.0f, t);
    rainAmount = rainIn * rainOut;

    float coverIn = smooth01(10.0f, 13.5f, t);
    float coverOut = 1.0f - smooth01(22.5f, 27.5f, t);
    sunCover = coverIn * coverOut;

    // Big ship passes once after rain (22s..34s)
    if (t >= 22.0f && t <= 34.0f) {
        if (!bigShipActive) {
            bigShipX = -210.0f;
            bigShipActive = true;
        }
    } else {
        bigShipActive = false;
    }

    // Sun stays high, hidden only by rain clouds, then sets 35..42s
    float sunSetOut = 1.0f - smooth01(35.0f, 42.0f, t);
    sunVis = sunSetOut * (1.0f - sunCover);
    moonVis = smooth01(42.0f, 49.0f, t);
    starBoost = smooth01(43.0f, 51.0f, t);

    // Crab appears once around 6s..13s and walks away
    if (!crabShownOnce && t >= 6.0f && t < 13.0f) {
        crabActive = true;
        crabX = 520.0f;
        crabY = 48.0f;
        crabTimer = 0.0f;
        crabDir = 1.0f;
    }

    // Speed boats only in early morning (0..12s), once
    if (t >= 1.5f && t < 12.0f) {
        if (!boats[0].done) boats[0].active = true;
        if (!boats[1].done) boats[1].active = true;
    }
}

static void update(float dt)
{
    T += dt;
    updateTimeline();

    for (int i = 0; i < NCL; i++) {
        clouds[i].x += clouds[i].v * dt;
        if (clouds[i].x > W + 180) {
            clouds[i].x = -180;
            clouds[i].y = rnd(470, 680);
        }
    }
    for (int i = 0; i < NBD; i++) {
        birds[i].x += birds[i].v * dt;
        birds[i].y += sin(T * 0.8f + birds[i].ph) * 0.3f;
        if (birds[i].x > W + 60) {
            birds[i].x = -60;
            birds[i].y = rnd(480, 640);
        }
    }

    if (bigShipActive) {
        bigShipX += 145.0f * dt;
        if (bigShipX > W + 240.0f) bigShipActive = false;
    }

    // Crab walks away
    if (crabActive) {
        crabTimer += dt;
        crabX += crabDir * 28.0f * dt;
        if (crabTimer > 2.8f) crabDir = -1.0f;
        if (crabTimer > 5.8f || crabX < 80.0f || crabX > 1180.0f) {
            crabActive = false;
            crabShownOnce = true;
        }
    }

    // 3 Dolphins - independent jumps at night
    if (moonVis > 0.20f) {
        for (int i = 0; i < 3; i++) {
            Dolphin& d = dolphins[i];
            if (!d.jumping) {
                d.jumpTimer -= dt;
                if (d.jumpTimer <= 0.0f) {
                    d.jumping = true;
                    d.phase = 0.0f;
                }
            } else {
                d.phase += dt * 0.85f; // jump duration ~1.2s
                if (d.phase >= 1.0f) {
                    d.jumping = false;
                    d.phase = 0.0f;
                    d.jumpTimer = d.interval + rnd(-0.6f, 0.8f);
                }
            }
        }
    } else {
        for (int i = 0; i < 3; i++) {
            dolphins[i].jumping = false;
            dolphins[i].phase = 0.0f;
        }
    }

    // Speed boats
    for (int i = 0; i < 2; i++) {
        if (boats[i].active && !boats[i].done) {
            boats[i].x += boats[i].dir * 210.0f * dt;
            if ((boats[i].dir > 0 && boats[i].x > W + 180.0f) ||
                (boats[i].dir < 0 && boats[i].x < -180.0f)) {
                boats[i].active = false;
                boats[i].done = true;
            }
        }
    }

    if (rainAmount > 0.01f) {
        for (int i = 0; i < NRAIN; i++) {
            rain[i].x += rain[i].vx * dt;
            rain[i].y += rain[i].vy * dt;
            if (rain[i].y < 0.0f || rain[i].x < -60.0f) {
                rain[i].x = rnd(0, W + 180);
                rain[i].y = rnd(H - 20, H + 50);
            }
        }
    }

    if (shoot.life > 0.0f) {
        shoot.x += shoot.vx * dt;
        shoot.y += shoot.vy * dt;
        shoot.life -= dt;
    } else if ((cur.f[STARS] > 0.6f || starBoost > 0.5f) && rand() % 260 == 0) {
        shoot.x = rnd(500, 1200);
        shoot.y = rnd(520, 690);
        shoot.vx = -rnd(500, 700);
        shoot.vy = -rnd(180, 300);
        shoot.life = 0.8f;
    }

    spawnFoam();

    for (size_t i = 0; i < parts.size();) {
        Part& p = parts[i];
        p.life -= dt;
        if (p.type == 1) {
            p.vy -= 520.0f * dt;
        } else {
            p.vx *= 0.992f;
            p.vy *= 0.992f;
            p.y += sin(T * 3.0f + p.x * 0.05f) * 0.12f;
        }
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        if (p.life <= 0.0f || p.y < 0.0f) {
            parts[i] = parts.back();
            parts.pop_back();
        } else {
            ++i;
        }
    }

    for (size_t i = 0; i < rings.size();) {
        rings[i].r += 140.0f * dt;
        rings[i].life -= dt * 0.9f;
        if (rings[i].life <= 0.0f) {
            rings[i] = rings.back();
            rings.pop_back();
        } else {
            ++i;
        }
    }
}

static void drawSky()
{
    Col stormDark = mk(0.14f, 0.17f, 0.25f);
    Col t = mixc(cur.c[TOP], stormDark, sunCover * 0.75f);
    Col m = mixc(cur.c[MID], stormDark, sunCover * 0.78f);
    Col b = mixc(cur.c[BOT], mk(0.22f, 0.26f, 0.33f), sunCover * 0.78f);

    glBegin(GL_TRIANGLE_STRIP);
    vtx(b, 1, 0, 240);   vtx(b, 1, W, 240);
    vtx(b, 1, 0, HZ);    vtx(b, 1, W, HZ);
    vtx(m, 1, 0, 480);   vtx(m, 1, W, 480);
    vtx(t, 1, 0, H);     vtx(t, 1, W, H);
    glEnd();
}

static void drawStars()
{
    float st = cl01(cur.f[STARS] + starBoost);
    if (st < 0.02f) return;
    for (int i = 0; i < NST; i++) {
        Star& s = stars[i];
        float fade = cl01((s.y - HZ - 20.0f) / 160.0f);
        float tw = 0.55f + 0.45f * sin(T * s.sp + s.ph);
        float a = st * fade * tw;
        glColor4f(1.0f, 1.0f, 0.92f, a);
        glPointSize(s.sz);
        glBegin(GL_POINTS);
        glVertex2f(s.x, s.y);
        glEnd();
        if (s.sz > 2.4f) {
            float l = 5.5f * tw + 2.0f;
            glLineWidth(1.0f);
            glBegin(GL_LINES);
            glVertex2f(s.x - l, s.y); glVertex2f(s.x + l, s.y);
            glVertex2f(s.x, s.y - l); glVertex2f(s.x, s.y + l);
            glEnd();
        }
    }
}

static void drawShoot()
{
    if (shoot.life <= 0.0f) return;
    float a = cl01(shoot.life / 0.8f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor4f(1, 1, 1, 0);
    glVertex2f(shoot.x - shoot.vx * 0.14f, shoot.y - shoot.vy * 0.14f);
    glColor4f(1, 1, 1, a);
    glVertex2f(shoot.x, shoot.y);
    glEnd();
}

static void drawSun()
{
    if (sunVis < 0.01f) return;
    float x = cur.f[SX], y = cur.f[SY], r = cur.f[SR];
    Col s = cur.c[SUNC], g = cur.c[GLOW];

    blendAdd();
    glowDisc(x, y, r * 8.0f, g, 0.28f * sunVis, 0.0f);
    glowDisc(x, y, r * 4.0f, g, 0.40f * sunVis, 0.0f);
    glowDisc(x, y, r * 2.2f, s, 0.60f * sunVis, 0.0f);

    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 16; k++) {
        float a = T * 0.05f + k * 2.0f * PI / 16.0f;
        float len = r * (5.0f + 1.5f * sin(T * 0.6f + k * 1.9f));
        setc(s, 0.20f * sunVis);
        glVertex2f(x + cos(a - 0.05f) * r * 1.1f, y + sin(a - 0.05f) * r * 1.1f);
        glVertex2f(x + cos(a + 0.05f) * r * 1.1f, y + sin(a + 0.05f) * r * 1.1f);
        setc(s, 0.0f);
        glVertex2f(x + cos(a) * len, y + sin(a) * len);
    }
    glEnd();
    blendNorm();

    disc(x, y, r, s, sunVis);
}

static void drawMoon()
{
    if (moonVis < 0.01f) return;
    float mx = 420.0f;
    float my = lerp1(360.0f, 565.0f, moonVis);
    float mr = 38.0f;
    Col mc = mk(0.96f, 0.97f, 0.90f);
    Col mg = mk(0.55f, 0.68f, 1.00f);

    blendAdd();
    glowDisc(mx, my, mr * 6.5f, mg, 0.26f * moonVis, 0.0f);
    glowDisc(mx, my, mr * 3.0f, mg, 0.38f * moonVis, 0.0f);
    blendNorm();

    disc(mx, my, mr, mc, moonVis);
    Col d = mk(0.65f, 0.69f, 0.68f);
    disc(mx - mr * 0.35f, my + mr * 0.25f, mr * 0.22f, d, 0.35f * moonVis);
    disc(mx + mr * 0.30f, my - mr * 0.20f, mr * 0.30f, d, 0.30f * moonVis);
    disc(mx + mr * 0.10f, my + mr * 0.50f, mr * 0.14f, d, 0.30f * moonVis);
}

static void drawCelestial()
{
    drawSun();
    drawMoon();
}

static void drawHill()
{
    Col c = mixc(cur.c[MID], mk(0.04f, 0.06f, 0.14f), 0.72f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 980; x <= W; x += 10) {
        float u = (x - 980.0f) / 340.0f;
        float h = 42.0f * pow(fabs(sin(PI * u)), 1.3f) + 3.0f * sin(x * 0.07f);
        vtx(c, 0.92f, (float)x, HZ - 8.0f);
        vtx(c, 0.92f, (float)x, HZ - 2.0f + h);
    }
    glEnd();
}

static void drawCloud(const Cloud& c)
{
    static const float ox[7] = { 0, 48, -50, 22, -22, 92, -90 };
    static const float oy[7] = { 0, -6, -8, 16, 14, -14, -14 };
    static const float rr[7] = { 46, 38, 36, 38, 34, 28, 26 };
    Col cc = mixc(cur.c[CLOUD], mk(0.22f, 0.25f, 0.32f), sunCover * 0.8f);
    Col sh = scl(cc, 0.70f);
    float boost = 1.0f + sunCover * 0.7f;
    for (int i = 0; i < 7; i++)
        glowDisc(c.x + ox[i] * c.s, c.y + oy[i] * c.s - 9.0f * c.s, rr[i] * c.s * 1.4f, sh, cl01(0.34f * boost), 0.0f);
    for (int i = 0; i < 7; i++)
        glowDisc(c.x + ox[i] * c.s, c.y + oy[i] * c.s, rr[i] * c.s * 1.3f, cc, cl01(0.55f * boost), 0.0f);
}

static void drawRainClouds()
{
    if (sunCover < 0.02f) return;
    Col darkCloud = mk(0.20f, 0.23f, 0.30f);
    for (int i = 0; i < 6; i++) {
        float cx = 140.0f + i * 200.0f + sin(T * 0.5f + i) * 30.0f;
        float cy = 535.0f + (i % 2) * 25.0f;
        glowDisc(cx, cy, 115.0f, darkCloud, 0.68f * sunCover, 0.0f);
        glowDisc(cx + 55.0f, cy - 8.0f, 98.0f, darkCloud, 0.62f * sunCover, 0.0f);
        glowDisc(cx - 55.0f, cy - 6.0f, 92.0f, darkCloud, 0.62f * sunCover, 0.0f);
    }
}

static void drawBird(const Bird& b)
{
    float a = cur.f[BIRD] * (1.0f - rainAmount * 0.85f);
    if (a < 0.02f) return;
    float f = sin(T * 7.0f + b.ph);
    float s = b.s;
    Col c = mulc(mk(0.12f, 0.12f, 0.16f), cur.c[TINT]);
    setc(c, 0.85f * a);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(b.x - 16.0f * s, b.y + 6.0f * f * s);
    glVertex2f(b.x - 8.0f * s, b.y + (4.0f + 1.5f * f) * s);
    glVertex2f(b.x, b.y);
    glVertex2f(b.x + 8.0f * s, b.y + (4.0f + 1.5f * f) * s);
    glVertex2f(b.x + 16.0f * s, b.y + 6.0f * f * s);
    glEnd();
}

static void drawOneDolphin(const Dolphin& d, float vis)
{
    if (!d.jumping || d.phase <= 0.01f || d.phase >= 0.99f) return;

    float u = d.phase;
    float dx = lerp1(d.startX, d.endX, u);
    float baseWater = waveY(3, dx);
    float arc = sin(PI * u) * 58.0f;
    float dy = baseWater - 12.0f + arc;
    float slope = cos(PI * u) * 0.65f;
    float ang = atan(slope) * 57.2958f;

    Col body = mk(0.45f, 0.62f, 0.86f);
    Col belly = mk(0.78f, 0.88f, 0.98f);

    glPushMatrix();
    glTranslatef(dx, dy, 0.0f);
    glRotatef(ang, 0.0f, 0.0f, 1.0f);

    glBegin(GL_POLYGON);
    setc(body, vis);
    glVertex2f(-28.0f, 3.0f);
    glVertex2f(-6.0f, 10.0f);
    glVertex2f(16.0f, 7.0f);
    glVertex2f(30.0f, 1.0f);
    glVertex2f(16.0f, -5.0f);
    glVertex2f(-6.0f, -6.0f);
    glEnd();

    glBegin(GL_POLYGON);
    setc(belly, 0.85f * vis);
    glVertex2f(-12.0f, -1.0f);
    glVertex2f(16.0f, -1.0f);
    glVertex2f(24.0f, -3.0f);
    glVertex2f(-8.0f, -5.5f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setc(body, vis);
    glVertex2f(-4.0f, 8.0f);
    glVertex2f(4.0f, 8.0f);
    glVertex2f(-2.0f, 20.0f);
    glEnd();

    glBegin(GL_TRIANGLES);
    setc(body, vis);
    glVertex2f(-25.0f, 2.0f);
    glVertex2f(-38.0f, 11.0f);
    glVertex2f(-35.0f, -6.0f);
    glEnd();

    glPopMatrix();

    if (u < 0.25f || u > 0.75f) {
        blendAdd();
        glowDisc(dx, baseWater, 20.0f, mk(0.75f, 0.88f, 1.0f), 0.35f * vis, 0.0f);
        blendNorm();
    }
}

static void drawNightDolphins()
{
    float vis = moonVis * cl01(cur.f[STARS] + starBoost);
    if (vis < 0.05f) return;
    for (int i = 0; i < 3; i++) {
        drawOneDolphin(dolphins[i], vis);
    }
}

static void drawLayer(int i)
{
    Col c = mixc(cur.c[SEA1], cur.c[SEA2], i / 5.0f);
    float sx = (moonVis > sunVis) ? 420.0f : cur.f[SX];
    float rf = cur.f[REFL] * (1.0f - sunCover * 0.9f);

    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float y = waveY(i, (float)x);
        float d = (x - sx) / (170.0f + i * 10.0f);
        float gl = exp(-d * d) * 0.35f * rf * (1.0f - i * 0.08f);
        Col top = addc(c, scl(cur.c[GLOW], gl));
        vtx(top, 1, (float)x, y);
        vtx(scl(c, 0.78f), 1, (float)x, y - 36.0f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float y = waveY(i, (float)x);
        vtx(scl(c, 0.78f), 1, (float)x, y - 36.0f);
        vtx(scl(c, 0.55f), 1, (float)x, 60.0f);
    }
    glEnd();

    glLineWidth(1.0f + i * 0.25f);
    glBegin(GL_LINE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float d = (x - sx) / 200.0f;
        float a = 0.12f + 0.05f * i + 0.3f * exp(-d * d) * rf;
        vtx(mixc(cur.c[FOAM], cur.c[GLOW], 0.25f), cl01(a), (float)x, waveY(i, (float)x) + 0.5f);
    }
    glEnd();
}

static void drawBigShip()
{
    if (!bigShipActive) return;

    int layer = 2;
    float y = waveY(layer, bigShipX) + 5.0f;
    float ya = waveY(layer, bigShipX - 55.0f);
    float yb = waveY(layer, bigShipX + 55.0f);
    float ang = atan2(yb - ya, 110.0f) * 57.2958f * 0.6f;

    Col tn = cur.c[TINT];
    Col darkHull = mulc(mk(0.14f, 0.17f, 0.24f), tn);
    Col redBand = mulc(mk(0.78f, 0.18f, 0.16f), tn);
    Col deckWhite = mulc(mk(0.90f, 0.92f, 0.95f), tn);
    Col stackCol = mulc(mk(0.85f, 0.32f, 0.14f), tn);

    glPushMatrix();
    glTranslatef(bigShipX, y, 0.0f);
    glRotatef(ang, 0.0f, 0.0f, 1.0f);
    glScalef(1.45f, 1.45f, 1.0f);

    glBegin(GL_POLYGON);
    setc(redBand, 1.0f);
    glVertex2f(-105.0f, 4.0f);
    glVertex2f(115.0f, 4.0f);
    glVertex2f(95.0f, -10.0f);
    glVertex2f(-85.0f, -10.0f);
    glEnd();

    glBegin(GL_POLYGON);
    setc(darkHull, 1.0f);
    glVertex2f(-112.0f, 22.0f);
    glVertex2f(126.0f, 22.0f);
    glVertex2f(115.0f, 4.0f);
    glVertex2f(-105.0f, 4.0f);
    glEnd();

    glBegin(GL_POLYGON);
    setc(deckWhite, 1.0f);
    glVertex2f(-55.0f, 42.0f);
    glVertex2f(35.0f, 42.0f);
    glVertex2f(42.0f, 22.0f);
    glVertex2f(-62.0f, 22.0f);
    glEnd();

    glBegin(GL_POLYGON);
    setc(scl(deckWhite, 0.90f), 1.0f);
    glVertex2f(-32.0f, 54.0f);
    glVertex2f(22.0f, 54.0f);
    glVertex2f(26.0f, 42.0f);
    glVertex2f(-36.0f, 42.0f);
    glEnd();

    glBegin(GL_POLYGON);
    setc(stackCol, 1.0f);
    glVertex2f(-14.0f, 70.0f);
    glVertex2f(4.0f, 70.0f);
    glVertex2f(6.0f, 54.0f);
    glVertex2f(-16.0f, 54.0f);
    glEnd();

    glLineWidth(2.5f);
    setc(deckWhite, 1.0f);
    glBegin(GL_LINES);
    glVertex2f(68.0f, 22.0f); glVertex2f(68.0f, 64.0f);
    glVertex2f(56.0f, 52.0f); glVertex2f(80.0f, 52.0f);
    glEnd();

    for (int i = 0; i < 6; i++) {
        disc(-48.0f + i * 15.0f, 32.0f, 2.5f, mk(0.20f, 0.35f, 0.55f), 1.0f);
    }

    glPopMatrix();
}

static void drawSpeedBoat(const SpeedBoat& b)
{
    if (!b.active || b.done) return;

    float y = waveY(2, b.x) + 4.0f;
    float ya = waveY(2, b.x - 40.0f);
    float yb = waveY(2, b.x + 40.0f);
    float ang = atan2(yb - ya, 80.0f) * 57.2958f * 0.5f;

    Col tn = cur.c[TINT];
    Col hull = mulc(mk(0.12f, 0.45f, 0.72f), tn);
    Col white = mulc(mk(0.95f, 0.95f, 0.97f), tn);
    Col red = mulc(mk(0.85f, 0.15f, 0.12f), tn);

    glPushMatrix();
    glTranslatef(b.x, y, 0.0f);
    glRotatef(ang, 0.0f, 0.0f, 1.0f);
    if (b.dir < 0) glScalef(-1.0f, 1.0f, 1.0f); // face direction of travel

    // Hull
    glBegin(GL_POLYGON);
    setc(hull, 1.0f);
    glVertex2f(-55.0f, 8.0f);
    glVertex2f(60.0f, 8.0f);
    glVertex2f(48.0f, -6.0f);
    glVertex2f(-42.0f, -6.0f);
    glEnd();

    // Deck
    glBegin(GL_POLYGON);
    setc(white, 1.0f);
    glVertex2f(-30.0f, 22.0f);
    glVertex2f(25.0f, 22.0f);
    glVertex2f(32.0f, 8.0f);
    glVertex2f(-38.0f, 8.0f);
    glEnd();

    // Windshield
    glBegin(GL_POLYGON);
    setc(mk(0.55f, 0.75f, 0.95f), 0.85f);
    glVertex2f(-8.0f, 32.0f);
    glVertex2f(12.0f, 32.0f);
    glVertex2f(14.0f, 22.0f);
    glVertex2f(-10.0f, 22.0f);
    glEnd();

    // Stripe
    glBegin(GL_QUADS);
    setc(red, 1.0f);
    glVertex2f(-50.0f, 3.0f);
    glVertex2f(55.0f, 3.0f);
    glVertex2f(53.0f, 0.0f);
    glVertex2f(-48.0f, 0.0f);
    glEnd();

    // Wake hint
    blendAdd();
    glowDisc(-50.0f, -2.0f, 18.0f, mk(0.7f, 0.9f, 1.0f), 0.25f, 0.0f);
    blendNorm();

    glPopMatrix();
}

static void drawReflection()
{
    float rf = cur.f[REFL] * (1.0f - sunCover * 0.9f);
    float sx = (moonVis > sunVis) ? 420.0f : cur.f[SX];
    if (rf < 0.01f) return;
    Col g = cur.c[GLOW];
    Col s = mixc(cur.c[SUNC], mk(1, 1, 1), 0.4f);

    blendAdd();
    glBegin(GL_QUADS);
    for (int j = 0; j < 26; j++) {
        float y1 = HZ - j * 8.0f, y2 = y1 - 8.0f;
        float w1 = 24.0f + j * 3.4f, w2 = 24.0f + (j + 1) * 3.4f;
        float a1 = rf * 0.42f * (1.0f - j / 26.0f);
        float a2 = rf * 0.42f * (1.0f - (j + 1) / 26.0f);
        float c1 = sx + sin(T * 0.9f + j * 0.35f) * (2.0f + j * 0.5f);
        float c2 = sx + sin(T * 0.9f + (j + 1) * 0.35f) * (2.0f + (j + 1) * 0.5f);
        vtx(g, 0, c1 - w1, y1); vtx(g, a1, c1, y1); vtx(g, a2, c2, y2); vtx(g, 0, c2 - w2, y2);
        vtx(g, a1, c1, y1); vtx(g, 0, c1 + w1, y1); vtx(g, 0, c2 + w2, y2); vtx(g, a2, c2, y2);
    }
    glEnd();

    glBegin(GL_QUADS);
    for (int j = 0; j < 48; j++) {
        float y = HZ - 3.0f - j * 4.1f;
        if (y < 125.0f) break;
        float hw = (8.0f + j * 1.6f) * (0.45f + 0.55f * fabs(sin(T * 2.3f + j * 1.37f)));
        float xo = sin(T * 1.7f + j * 0.9f) * (4.0f + j * 0.9f);
        float a = rf * (0.85f - j / 64.0f) * (0.3f + 0.7f * fabs(sin(T * 3.1f + j * 2.3f)));
        setc(s, cl01(a));
        glVertex2f(sx + xo - hw, y);
        glVertex2f(sx + xo + hw, y);
        glVertex2f(sx + xo + hw, y + 1.8f);
        glVertex2f(sx + xo - hw, y + 1.8f);
    }
    glEnd();
    blendNorm();
}

static void drawShore()
{
    Col sd = mixc(cur.c[SAND], mk(0.30f, 0.27f, 0.24f), rainAmount * 0.45f);
    Col wt = mixc(cur.c[WET], mk(0.18f, 0.17f, 0.16f), rainAmount * 0.45f);

    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float sy = shoreY((float)x);
        vtx(sd, 1, (float)x, sy - 48.0f);
        vtx(scl(sd, 0.92f), 1, (float)x, 0.0f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float sy = shoreY((float)x);
        vtx(wt, 1, (float)x, sy);
        vtx(sd, 1, (float)x, sy - 48.0f);
    }
    glEnd();

    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NDOT; i++) {
        if (i % 2) setc(scl(sd, 0.72f), 0.5f);
        else setc(scl(sd, 1.15f), 0.5f);
        glVertex2f(dotx[i], doty[i]);
    }
    glEnd();

    Col wc = mixc(cur.c[SEA2], cur.c[FOAM], 0.4f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float sy = shoreY((float)x);
        float run = swashRun((float)x);
        vtx(wc, 0.1f, (float)x, sy + 2.0f);
        vtx(wc, 0.55f, (float)x, sy - run);
    }
    glEnd();

    Col fc = cur.c[FOAM];
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float sy = shoreY((float)x);
        vtx(fc, 0.9f, (float)x, sy - swashRun((float)x));
    }
    glEnd();

    glLineWidth(1.2f);
    glBegin(GL_LINE_STRIP);
    for (int x = 0; x <= W; x += 8) {
        float sy = shoreY((float)x);
        vtx(fc, 0.4f, (float)x, sy - swashRun((float)x) * 0.55f);
    }
    glEnd();

    glPointSize(2.2f);
    glBegin(GL_POINTS);
    for (int x = 0; x <= W; x += 5) {
        if (noise1(x * 1.3f) > 0.45f) {
            float sy = shoreY((float)x);
            float y = sy - swashRun((float)x) - 1.5f - noise1(x * 3.1f) * 5.0f * (0.5f + 0.5f * sin(T * 2.0f + x));
            setc(fc, 0.8f);
            glVertex2f((float)x, y);
        }
    }
    glEnd();
}

static void drawSandCrab()
{
    if (!crabActive) return;

    float step = sin(T * 18.0f) * 2.2f;
    Col tn = cur.c[TINT];
    Col shell = mulc(mk(0.86f, 0.30f, 0.16f), tn);
    Col legC = mulc(mk(0.62f, 0.18f, 0.10f), tn);

    glPushMatrix();
    glTranslatef(crabX, crabY, 0.0f);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0, 0, 0, 0.20f);
    glVertex2f(0.0f, -4.0f);
    for (int i = 0; i <= 16; i++) {
        float a = 2.0f * PI * i / 16.0f;
        glVertex2f(cos(a) * 14.0f, -4.0f + sin(a) * 3.0f);
    }
    glEnd();

    glLineWidth(2.0f);
    setc(legC, 1.0f);
    for (int s = -1; s <= 1; s += 2) {
        for (int l = 0; l < 3; l++) {
            float lx = s * (7.0f + l * 4.0f);
            float ly = (l == 1 ? step : -step);
            glBegin(GL_LINE_STRIP);
            glVertex2f(s * 6.0f, 1.0f);
            glVertex2f(lx, 5.0f + ly);
            glVertex2f(lx + s * 3.0f, -2.0f);
            glEnd();
        }
    }

    glLineWidth(2.4f);
    glBegin(GL_LINES);
    glVertex2f(-8.0f, 3.0f); glVertex2f(-15.0f, 8.0f);
    glVertex2f(8.0f, 3.0f);  glVertex2f(15.0f, 8.0f);
    glEnd();
    disc(-16.0f, 9.0f, 3.5f, shell, 1.0f);
    disc(16.0f, 9.0f, 3.5f, shell, 1.0f);

    glBegin(GL_TRIANGLE_FAN);
    setc(shell, 1.0f);
    glVertex2f(0.0f, 2.0f);
    for (int i = 0; i <= 20; i++) {
        float a = 2.0f * PI * i / 20.0f;
        glVertex2f(cos(a) * 10.0f, 2.0f + sin(a) * 6.5f);
    }
    glEnd();

    disc(-3.5f, 8.5f, 1.5f, mk(0.08f, 0.08f, 0.10f), 1.0f);
    disc(3.5f, 8.5f, 1.5f, mk(0.08f, 0.08f, 0.10f), 1.0f);

    glPopMatrix();
}

static void drawBeachBall()
{
    // Only during day (before sunset and no heavy rain)
    float dayVis = cur.f[BIRD] * (1.0f - rainAmount * 0.9f) * (1.0f - moonVis);
    if (dayVis < 0.05f) return;

    float bx = 760.0f + sin(T * 1.4f) * 35.0f;
    float by = 56.0f + fabs(sin(T * 2.6f)) * 18.0f;
    float br = 12.0f;
    Col tn = cur.c[TINT];

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0, 0, 0, 0.18f * dayVis);
    glVertex2f(bx, 42.0f);
    for (int i = 0; i <= 16; i++) {
        float a = 2.0f * PI * i / 16.0f;
        glVertex2f(bx + cos(a) * 14.0f, 42.0f + sin(a) * 3.5f);
    }
    glEnd();

    disc(bx, by, br, mulc(mk(0.98f, 0.98f, 0.98f), tn), dayVis);

    Col panels[3] = {
        mulc(mk(0.92f, 0.22f, 0.20f), tn),
        mulc(mk(0.15f, 0.55f, 0.92f), tn),
        mulc(mk(0.98f, 0.78f, 0.12f), tn)
    };
    for (int s = 0; s < 3; s++) {
        float a0 = s * (2.0f * PI / 3.0f) + T * 1.5f;
        float a1 = a0 + 0.75f;
        glBegin(GL_TRIANGLE_FAN);
        setc(panels[s], dayVis);
        glVertex2f(bx, by);
        for (int k = 0; k <= 8; k++) {
            float a = a0 + (a1 - a0) * k / 8.0f;
            glVertex2f(bx + cos(a) * br, by + sin(a) * br);
        }
        glEnd();
    }
}

static void drawUmbrella(float x, float y, float s, const Col& a, const Col& b)
{
    Col tn = cur.c[TINT];
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0, 0, 0, 0.16f);
    glVertex2f(x + 34.0f * s, y - 4.0f * s);
    for (int i = 0; i <= 24; i++) {
        float t = 2.0f * PI * i / 24.0f;
        glVertex2f(x + 34.0f * s + cos(t) * 62.0f * s, y - 4.0f * s + sin(t) * 9.0f * s);
    }
    glEnd();

    glLineWidth(3.0f);
    setc(mulc(mk(0.75f, 0.75f, 0.78f), tn), 1);
    glBegin(GL_LINES);
    glVertex2f(x, y);
    glVertex2f(x, y + 100.0f * s);
    glEnd();

    float cy = y + 90.0f * s;
    float R = 58.0f * s;
    glBegin(GL_TRIANGLES);
    for (int k = 0; k < 8; k++) {
        float x1 = x - R + 2.0f * R * k / 8.0f;
        float x2 = x - R + 2.0f * R * (k + 1) / 8.0f;
        float y1 = cy - 6.0f * s * sin(PI * k / 8.0f);
        float y2 = cy - 6.0f * s * sin(PI * (k + 1) / 8.0f);
        setc(mulc((k % 2) ? a : b, tn), 1);
        glVertex2f(x, cy + 30.0f * s);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
    }
    glEnd();
    disc(x, cy + 31.0f * s, 3.0f * s, mulc(mk(0.9f, 0.9f, 0.9f), tn), 1.0f);
}

static void drawPalm(float px, float py, float h, float bend, float s, float ph)
{
    Col tn = cur.c[TINT];
    Col trunk = mulc(mk(0.36f, 0.23f, 0.12f), tn);
    float sw = sin(T * 0.9f + ph) * 3.0f;

    glBegin(GL_TRIANGLE_STRIP);
    for (int k = 0; k <= 16; k++) {
        float u = k / 16.0f;
        float cx = px + bend * u * u + sw * u;
        float cy = py + h * u;
        float w = (9.0f - 4.0f * u) * s;
        Col c = scl(trunk, (k % 2) ? 1.0f : 0.82f);
        setc(c, 1);
        glVertex2f(cx - w, cy);
        glVertex2f(cx + w, cy);
    }
    glEnd();

    float tx = px + bend + sw;
    float ty = py + h;
    Col leaf = mulc(mk(0.10f, 0.36f, 0.14f), tn);
    for (int k = 0; k < 9; k++) {
        float a = PI * (0.02f + 0.96f * k / 8.0f) + sin(T * 1.3f + ph + k) * 0.05f;
        float L = 105.0f * s * ((k % 2) ? 1.0f : 0.85f);
        Col lc = scl(leaf, 0.8f + 0.1f * (k % 3));
        float nx = -sin(a), ny = cos(a);
        glBegin(GL_TRIANGLE_STRIP);
        for (int m = 0; m <= 12; m++) {
            float u = m / 12.0f;
            float lx = tx + cos(a) * L * u;
            float ly = ty + sin(a) * L * u * 0.55f - 60.0f * s * u * u;
            float hw = 10.0f * s * sin(PI * u);
            setc(lc, 1);
            glVertex2f(lx + nx * hw, ly + ny * hw);
            glVertex2f(lx - nx * hw, ly - ny * hw);
        }
        glEnd();
    }
    Col nut = mulc(mk(0.30f, 0.18f, 0.08f), tn);
    disc(tx - 6.0f * s, ty - 7.0f * s, 5.0f * s, nut, 1.0f);
    disc(tx + 6.0f * s, ty - 8.0f * s, 5.0f * s, nut, 1.0f);
    disc(tx, ty - 11.0f * s, 5.0f * s, nut, 1.0f);
}

static void drawRain()
{
    if (rainAmount < 0.01f) return;
    int active = (int)(NRAIN * rainAmount);
    glLineWidth(1.3f);
    glBegin(GL_LINES);
    for (int i = 0; i < active; i++) {
        glColor4f(0.76f, 0.88f, 1.00f, 0.50f * rainAmount);
        glVertex2f(rain[i].x, rain[i].y);
        glColor4f(0.76f, 0.88f, 1.00f, 0.04f * rainAmount);
        glVertex2f(rain[i].x - rain[i].vx * 0.03f, rain[i].y - rain[i].vy * 0.03f);
    }
    glEnd();
}

static void drawParticles()
{
    for (size_t i = 0; i < parts.size(); i++) {
        Part& p = parts[i];
        float k = p.life / p.mx;
        float a = (p.type == 0) ? cl01(k * 1.6f) * 0.85f : cl01(k * 1.4f);
        glPointSize(p.size * (0.5f + 0.5f * k));
        glColor4f(p.r, p.g, p.b, a);
        glBegin(GL_POINTS);
        glVertex2f(p.x, p.y);
        glEnd();
    }
}

static void drawRings()
{
    Col fc = cur.c[FOAM];
    glLineWidth(2.0f);
    for (size_t i = 0; i < rings.size(); i++) {
        Ring& r = rings[i];
        if (r.r <= 0.0f) continue;
        setc(fc, 0.7f * r.life);
        glBegin(GL_LINE_STRIP);
        for (int k = 0; k <= 36; k++) {
            float a = 2.0f * PI * k / 36.0f;
            glVertex2f(r.x + cos(a) * r.r, r.y + sin(a) * r.r * 0.32f);
        }
        glEnd();
        setc(fc, 0.35f * r.life);
        glBegin(GL_LINE_STRIP);
        for (int k = 0; k <= 36; k++) {
            float a = 2.0f * PI * k / 36.0f;
            glVertex2f(r.x + cos(a) * r.r * 0.6f, r.y + sin(a) * r.r * 0.6f * 0.32f);
        }
        glEnd();
    }
}

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    blendNorm();

    drawSky();
    drawStars();
    drawShoot();
    drawCelestial();
    drawRainClouds();
    drawHill();
    for (int i = 0; i < NCL; i++) drawCloud(clouds[i]);
    for (int i = 0; i < NBD; i++) drawBird(birds[i]);

    for (int i = 0; i < 6; i++) {
        if (i == 2) {
            drawBigShip();
            drawSpeedBoat(boats[0]);
            drawSpeedBoat(boats[1]);
        }
        drawLayer(i);
        if (i == 3) drawNightDolphins();
    }

    drawReflection();
    drawShore();

    drawUmbrella(200.0f, 52.0f, 1.0f, mk(0.85f, 0.15f, 0.15f), mk(0.96f, 0.96f, 0.96f));
    drawUmbrella(440.0f, 36.0f, 0.85f, mk(0.95f, 0.75f, 0.10f), mk(0.96f, 0.96f, 0.96f));
    drawBeachBall();
    drawSandCrab();
    drawPalm(1120.0f, 70.0f, 250.0f, -50.0f, 1.0f, 0.0f);
    drawPalm(1215.0f, 50.0f, 205.0f, 30.0f, 0.85f, 2.0f);

    drawParticles();
    drawRings();
    drawRain();

    glutSwapBuffers();
}

static void timer(int)
{
    if (!paused) update(0.016f);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void reshape(int w, int h)
{
    if (h == 0) h = 1;
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void keyboard(unsigned char k, int, int)
{
    if (k == '1' || k == '2' || k == '3') {
        manualMode = k - '0';
    } else if (k == '0') {
        manualMode = 0;
    } else if (k == ' ') {
        paused = !paused;
    } else if (k == 'r' || k == 'R') {
        paused = false;
        initScene();
    } else if (k == 27) {
        exit(0);
    }
}

static void mouse(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float mx = x * (float)W / (float)winW;
        float my = (winH - y) * (float)H / (float)winH;
        spawnSplash(mx, my);
    }
}

static void init()
{
    glClearColor(0, 0, 0, 1);
    glEnable(GL_BLEND);
    blendNorm();
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    initScene();
}

int main(int argc, char** argv)
{
    srand((unsigned int)time(0));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("Cox's Bazar Sea Beach");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
