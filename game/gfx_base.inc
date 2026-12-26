/*
 * gfx_base.inc - software texture atlas and batched 2D GU sprite renderer
 * Part of the single-translation-unit Soul Knight PSP prototype.
 */

#define ATLAS_SIZE 256

static uint32_t g_atlas[ATLAS_SIZE * ATLAS_SIZE] __attribute__((aligned(16)));

static inline uint32_t mkRGBA(int r, int g, int b, int a) {
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    if (a < 0) a = 0; if (a > 255) a = 255;
    return ((uint32_t)a << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

static inline uint32_t hexColor(uint32_t rgb, int alpha = 255) {
    return mkRGBA((int)((rgb >> 16) & 0xFF), (int)((rgb >> 8) & 0xFF), (int)(rgb & 0xFF), alpha);
}

static inline int clampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* ------------------------------------------------------------------ */
/* Region table                                                        */
/* ------------------------------------------------------------------ */
enum RegionId {
    REG_TILES_BEGIN = 0,
    REG_FLOOR_A = 0, REG_FLOOR_B, REG_FLOOR_MOSS, REG_FLOOR_DARK,
    REG_WALL_TOP, REG_WALL_FACE, REG_GATE, REG_SPIKE_DOWN, REG_SPIKE_UP,
    REG_CHEST, REG_CHEST_OPEN, REG_BARREL, REG_CRATE, REG_CORRIDOR,
    REG_PORTAL0, REG_PORTAL1,
    REG_GOLD_CHEST, REG_GOLD_CHEST_OPEN,
    REG_BULLET_PLAYER, REG_BULLET_ENEMY, REG_BULLET_FLAME, REG_BULLET_BOSS,
    REG_COIN, REG_MANA, REG_HEART, REG_SHELL, REG_TELEPORT, REG_SHADOW,
    REG_POTION, REG_SPARK, REG_MUZZLE, REG_PUFF,
    REG_W_PISTOL, REG_W_AK, REG_W_SHOTGUN, REG_W_LASER, REG_W_SWORD, REG_W_STAFF,
    REG_KNIGHT0, REG_KNIGHT1, REG_KNIGHT2,
    REG_ROGUE0, REG_ROGUE1, REG_ROGUE2,
    REG_GOBLIN_SHOOTER0, REG_GOBLIN_SHOOTER1,
    REG_GOBLIN_SPEAR0, REG_GOBLIN_SPEAR1,
    REG_BOAR0, REG_BOAR1,
    REG_TURRET0, REG_TURRET1,
    REG_SHAMAN0, REG_SHAMAN1,
    REG_SLIME0, REG_SLIME1,
    REG_COLOSSUS0, REG_COLOSSUS1,
    REG_BOSS_ORB,
    REG_COUNT
};

struct TexRegion {
    short x, y, w, h;
};

static TexRegion g_regions[REG_COUNT];

static void setRegion(RegionId id, int x, int y, int w, int h) {
    g_regions[id].x = (short)x;
    g_regions[id].y = (short)y;
    g_regions[id].w = (short)w;
    g_regions[id].h = (short)h;
}

/* ------------------------------------------------------------------ */
/* Atlas raw pixel helpers                                             */
/* ------------------------------------------------------------------ */
static inline void apx(int x, int y, uint32_t c) {
    if (x < 0 || x >= ATLAS_SIZE || y < 0 || y >= ATLAS_SIZE) return;
    g_atlas[y * ATLAS_SIZE + x] = c;
}

static void afill(int x, int y, int w, int h, uint32_t c) {
    for (int yy = y; yy < y + h; ++yy) {
        for (int xx = x; xx < x + w; ++xx) apx(xx, yy, c);
    }
}

static void acircle(int cx, int cy, int r, uint32_t c) {
    for (int yy = -r; yy <= r; ++yy) {
        for (int xx = -r; xx <= r; ++xx) {
            if (xx * xx + yy * yy <= r * r) apx(cx + xx, cy + yy, c);
        }
    }
}

static void aellipse(int cx, int cy, int rx, int ry, uint32_t c) {
    for (int yy = -ry; yy <= ry; ++yy) {
        for (int xx = -rx; xx <= rx; ++xx) {
            float dx = (float)xx / (float)(rx > 0 ? rx : 1);
            float dy = (float)yy / (float)(ry > 0 ? ry : 1);
            if (dx * dx + dy * dy <= 1.0f) apx(cx + xx, cy + yy, c);
        }
    }
}

static void aring(int cx, int cy, int rOuter, int rInner, uint32_t c) {
    for (int yy = -rOuter; yy <= rOuter; ++yy) {
        for (int xx = -rOuter; xx <= rOuter; ++xx) {
            int d = xx * xx + yy * yy;
            if (d <= rOuter * rOuter && d >= rInner * rInner) apx(cx + xx, cy + yy, c);
        }
    }
}

static void aline(int x0, int y0, int x1, int y1, uint32_t c, int thick = 1) {
    int dx = x1 - x0, dy = y1 - y0;
    int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    if (steps == 0) { apx(x0, y0, c); return; }
    for (int i = 0; i <= steps; ++i) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        if (thick <= 1) apx(x, y, c);
        else acircle(x, y, thick / 2, c);
    }
}

static void aellipseOutline(int cx, int cy, int rx, int ry, uint32_t c) {
    for (int yy = -ry - 1; yy <= ry + 1; ++yy) {
        for (int xx = -rx - 1; xx <= rx + 1; ++xx) {
            float dx = (float)xx / (float)(rx > 0 ? rx : 1);
            float dy = (float)yy / (float)(ry > 0 ? ry : 1);
            float d = dx * dx + dy * dy;
            if (d <= 1.08f && d >= 0.88f) apx(cx + xx, cy + yy, c);
        }
    }
}

static uint32_t hash2(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)(x * 374761393) + (uint32_t)(y * 668265263) + s * 362437u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* ------------------------------------------------------------------ */
/* Batched textured vertex renderer                                    */
/* ------------------------------------------------------------------ */
struct TVertex {
    float u, v;
    uint32_t color;
    float x, y, z;
};

#define MAX_BATCH_VERTS 6144
#define BATCH_BLOCKS 10
/* One block per flush: every DrawArray issued during a frame keeps pointing
 * at its own vertex storage until the GU finishes the display list. */
static TVertex g_vbuf[BATCH_BLOCKS][MAX_BATCH_VERTS] __attribute__((aligned(16)));
static int g_vcount = 0;
static int g_vblock = 0;
static bool g_batchOverflow = false;

static void beginVertexBatch() {
    g_vblock = 0;
    g_vcount = 0;
    g_batchOverflow = false;
}

static void flushBatch() {
    if (g_vcount > 0 && !g_batchOverflow) {
        sceGuDrawArray(GU_TRIANGLES,
                       GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                       g_vcount, 0, g_vbuf[g_vblock]);
        g_vcount = 0;
        g_vblock++;
        if (g_vblock >= BATCH_BLOCKS) {
            g_vblock = BATCH_BLOCKS - 1;
            g_batchOverflow = true;
        }
    }
}

static inline void pushVert(float u, float v, uint32_t color, float x, float y) {
    TVertex *dst = &g_vbuf[g_vblock][g_vcount];
    dst->u = u;
    dst->v = v;
    dst->color = color;
    dst->x = x;
    dst->y = y;
    dst->z = 0.0f;
    g_vcount++;
}

static inline float invAtlas(float v) { return v * (1.0f / (float)ATLAS_SIZE); }

/* Push an arbitrary quad given 4 corners (TL,TR,BR,BL) and UV rectangle */
static void pushQuadUV(float u0, float v0, float u1, float v1, uint32_t color,
                       float x0, float y0, float x1, float y1,
                       float x2, float y2, float x3, float y3) {
    if (g_vcount + 6 > MAX_BATCH_VERTS) flushBatch();
    if (g_batchOverflow) return;
    pushVert(u0, v0, color, x0, y0);
    pushVert(u1, v0, color, x1, y1);
    pushVert(u1, v1, color, x2, y2);
    pushVert(u0, v0, color, x0, y0);
    pushVert(u1, v1, color, x2, y2);
    pushVert(u0, v1, color, x3, y3);
}

/* Axis aligned textured sprite from the atlas */
static void drawSprite(RegionId id, float x, float y, float w, float h,
                       bool flipX = false, uint32_t color = 0xFFFFFFFF) {
    const TexRegion &r = g_regions[id];
    float u0 = invAtlas((float)r.x);
    float v0 = invAtlas((float)r.y);
    float u1 = invAtlas((float)(r.x + r.w));
    float v1 = invAtlas((float)(r.y + r.h));
    if (flipX) { float t = u0; u0 = u1; u1 = t; }
    pushQuadUV(u0, v0, u1, v1, color, x, y, x + w, y, x + w, y + h, x, y + h);
}

/* Rotated textured sprite. Local texture rectangle maps to w x h pixels,
 * rotated around (px,py) by angle radians (screen space, +Y down). */
static void drawSpriteRotRect(RegionId id, float px, float py, float angle,
                              float lx0, float ly0, float lx1, float ly1,
                              uint32_t color = 0xFFFFFFFF, bool flipX = false,
                              float uInset = 0.0f, float vInset = 0.0f) {
    const TexRegion &r = g_regions[id];
    float u0 = invAtlas((float)r.x + uInset);
    float v0 = invAtlas((float)r.y + vInset);
    float u1 = invAtlas((float)(r.x + r.w) - uInset);
    float v1 = invAtlas((float)(r.y + r.h) - vInset);
    if (flipX) { float t = u0; u0 = u1; u1 = t; }
    float c = cosf(angle), s = sinf(angle);
    float cx[4] = { lx0, lx1, lx1, lx0 };
    float cy[4] = { ly0, ly0, ly1, ly1 };
    float xs[4], ys[4];
    for (int i = 0; i < 4; ++i) {
        xs[i] = px + cx[i] * c - cy[i] * s;
        ys[i] = py + cx[i] * s + cy[i] * c;
    }
    pushQuadUV(u0, v0, u1, v1, color, xs[0], ys[0], xs[1], ys[1], xs[2], ys[2], xs[3], ys[3]);
}

/* Solid coloured rectangle using the white texel at (255,255) */
static void drawRect(float x, float y, float w, float h, uint32_t color) {
    if (w <= 0.0f || h <= 0.0f) return;
    float u = invAtlas(255.5f), v = invAtlas(255.5f);
    pushQuadUV(u, v, u, v, color, x, y, x + w, y, x + w, y + h, x, y + h);
}

static void drawRectOutline(float x, float y, float w, float h, float t, uint32_t color) {
    drawRect(x, y, w, t, color);
    drawRect(x, y + h - t, w, t, color);
    drawRect(x, y + t, t, h - 2.0f * t, color);
    drawRect(x + w - t, y + t, t, h - 2.0f * t, color);
}

/* Small filled circle/ring built from rectangles (used for procedural FX) */
static void drawCircleRect(float cx, float cy, float radius, uint32_t color) {
    if (radius <= 0.0f) return;
    int ir = (int)(radius + 0.5f);
    for (int dy = -ir; dy <= ir; ++dy) {
        float yy = (float)dy;
        float d2 = radius * radius - yy * yy;
        if (d2 < 0.0f) continue;
        float half = sqrtf(d2);
        drawRect(cx - half, cy + yy, half * 2.0f, 1.0f, color);
    }
}

static void drawRingRect(float cx, float cy, float radius, float thickness, uint32_t color) {
    if (radius <= 0.0f || thickness <= 0.0f) return;
    float inner = radius - thickness;
    if (inner < 0.0f) inner = 0.0f;
    int ir = (int)(radius + 0.5f);
    for (int dy = -ir; dy <= ir; ++dy) {
        float yy = (float)dy;
        float outerD2 = radius * radius - yy * yy;
        if (outerD2 < 0.0f) continue;
        float o = sqrtf(outerD2);
        float innerD2 = inner * inner - yy * yy;
        if (innerD2 > 0.0f) {
            float in = sqrtf(innerD2);
            drawRect(cx - o, cy + yy, o - in, 1.0f, color);
            drawRect(cx + in, cy + yy, o - in, 1.0f, color);
        } else {
            drawRect(cx - o, cy + yy, o * 2.0f, 1.0f, color);
        }
    }
}

/* Rotated line/rectangle from point A to B with given thickness */
static void drawBeamRect(float x0, float y0, float x1, float y1, float thickness, uint32_t color) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float nx = -dy / len * (thickness * 0.5f);
    float ny = dx / len * (thickness * 0.5f);
    float u = invAtlas(255.5f), v = invAtlas(255.5f);
    pushQuadUV(u, v, u, v, color,
               x0 + nx, y0 + ny, x1 + nx, y1 + ny,
               x1 - nx, y1 - ny, x0 - nx, y0 - ny);
}
