/*
 * world.inc - RNG, dungeon floor layout (5x5 room grid), tile map,
 * pools and entity spawn helpers.
 */

#define TILE_SIZE 16
#define MAP_W 80
#define MAP_H 60
#define ROOM_GRID 5
#define ROOM_FLOOR_W 12
#define ROOM_FLOOR_H 8
#define ROOM_PITCH_X 16
#define ROOM_PITCH_Y 12
#define WORLD_W (MAP_W * TILE_SIZE)
#define WORLD_H (MAP_H * TILE_SIZE)

static uint32_t g_rngState = 0x12345678u;

static uint32_t rngNext() {
    uint32_t x = g_rngState;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g_rngState = x;
    return x;
}
static int rngInt(int n) { return n > 0 ? (int)(rngNext() % (uint32_t)n) : 0; }
static float rngFloat() { return (float)(rngNext() & 0xFFFFFFu) / 16777216.0f; }
static float rngRange(float a, float b) { return a + (b - a) * rngFloat(); }

/* Tile types */
enum TileType {
    T_VOID = 0, T_FLOOR, T_FLOOR_DARK, T_FLOOR_MOSS, T_FLOOR_CRACK,
    T_CORRIDOR, T_WALL, T_GATE, T_SPIKE, T_PORTAL
};

/* Room types / states */
enum RoomType { RT_NONE = 0, RT_START, RT_COMBAT, RT_GOLD, RT_BOSS };
enum RoomState { RS_IDLE = 0, RS_ACTIVE, RS_CLEARED };

/* Weapon definitions */
enum WeaponId { W_PISTOL = 0, W_AK, W_SHOTGUN, W_LASER, W_SWORD, W_STAFF, WEAPON_COUNT };

struct WeaponDef {
    const char *name;
    int cost;
    float damage;
    float interval;
    int pellets;
    float spread;
    float speed;
    float life;
};

static const WeaponDef kWeapons[WEAPON_COUNT] = {
    {"BAD PISTOL",    0, 3.0f, 0.26f, 1, 0.03f, 430.0f, 0.65f},
    {"AK-47",         1, 2.2f, 0.085f, 1, 0.06f, 540.0f, 0.55f},
    {"SHOTGUN",       2, 2.1f, 0.52f, 5, 0.34f, 440.0f, 0.32f},
    {"LASER",         3, 6.0f, 0.40f, 1, 0.00f, 0.0f, 0.0f},
    {"KNIGHT'S SWORD", 0, 5.5f, 0.32f, 1, 0.00f, 0.0f, 0.0f},
    {"STAFF OF FLAME", 2, 2.4f, 0.32f, 4, 0.26f, 290.0f, 0.80f},
};

static const RegionId kWeaponTex[WEAPON_COUNT] = {
    REG_W_PISTOL, REG_W_AK, REG_W_SHOTGUN, REG_W_LASER, REG_W_SWORD, REG_W_STAFF
};

/* Enemy types */
enum EnemyType {
    ET_SHOOTER = 0, ET_SPEAR, ET_BOAR, ET_TURRET, ET_SHAMAN,
    ET_BOSS_SLIME, ET_BOSS_KNIGHT
};

/* Pickup types */
enum PickupType { PK_COIN = 0, PK_MANA, PK_HEART, PK_WEAPON, PK_POTION };
enum BreakableType { BK_BARREL = 0, BK_CRATE };

#define MAX_ENEMIES 48
#define MAX_BULLETS 384
#define MAX_PICKUPS 128
#define MAX_CHESTS 16
#define MAX_BREAKABLES 64
#define MAX_PARTICLES 320
#define MAX_BEAMS 8
#define MAX_SLASHES 8

struct Room {
    uint8_t exists, type, state, visited;
    int8_t gx, gy;
    int16_t x0, y0;
    float cx, cy;
    int wave, wavesTotal;
    float waveTimer;
    bool spawningWave;
};

struct Enemy {
    uint8_t active, type, isBoss;
    int8_t room;
    float x, y, vx, vy;
    float hp, maxHp;
    float radius;
    float hitFlash, burnTime, burnTick;
    float timer, stateTime;
    int phase;
    float aimAngle;
    float anim;
    float knockX, knockY;
    bool charging;
    float chargeVx, chargeVy;
};

struct Bullet {
    uint8_t active;
    uint8_t visual;      /* 0 player, 1 enemy, 2 flame, 3 boss orb */
    bool fromPlayer;
    bool crit;
    float x, y, vx, vy;
    float radius, damage, life;
    float burn;
    int pierce;
};

struct Pickup {
    uint8_t active, type;
    int16_t weaponId;
    int amount;
    float x, y, vx, vy, life, age;
    float bob;
};

struct Chest {
    uint8_t active, open, golden, opened;
    int16_t weaponId;
    float x, y, openTimer;
};

struct Breakable {
    uint8_t active, kind, exploding;
    int hp;
    float x, y, hitFlash, fuse;
};

struct Particle {
    uint8_t active, kind;
    float x, y, vx, vy;
    float life, maxLife;
    float size, gravity;
    uint32_t color;
};

struct Beam {
    uint8_t active;
    float x0, y0, x1, y1;
    float life, maxLife;
    float width;
    uint32_t color;
};

struct Slash {
    uint8_t active;
    float x, y, angle;
    float life, maxLife;
    float radius, halfArc;
    uint32_t color;
    bool crit;
};

struct Player {
    int character;       /* 0 knight, 1 rogue */
    float x, y;
    float hp, maxHp;
    float armor, maxArmor;
    float energy, maxEnergy;
    float vx, vy;
    float aimAngle;
    int facing;
    int weapons[2];
    int curWeapon;
    float fireCooldown;
    float skillCooldown, skillMaxCooldown;
    float dualTimer;
    float dodgeTimer, dodgeAngle;
    float invuln;
    float armorDelay;
    float animTime;
    bool moving;
    float hitFlash;
    float interactCooldown;
    float punchCooldown;
    float critFlash;
    float skillFlash;
    bool critNext;
    float moveX, moveY;
};

static uint8_t g_tiles[MAP_H][MAP_W];
static int8_t g_roomMap[MAP_H][MAP_W];
static Room g_rooms[ROOM_GRID * ROOM_GRID];
static uint8_t g_mapH[ROOM_GRID][ROOM_GRID];  /* edge (x,y)-(x+1,y) */
static uint8_t g_mapV[ROOM_GRID][ROOM_GRID];  /* edge (x,y)-(x,y+1) */

static Enemy g_enemies[MAX_ENEMIES];
static Bullet g_bullets[MAX_BULLETS];
static Pickup g_pickups[MAX_PICKUPS];
static Chest g_chests[MAX_CHESTS];
static Breakable g_breakables[MAX_BREAKABLES];
static Particle g_particles[MAX_PARTICLES];
static Beam g_beams[MAX_BEAMS];
static Slash g_slashes[MAX_SLASHES];

static Player g_player;
static int g_floor = 1;
static int g_coins = 0;
static int g_curRoom = -1;
static int g_kills = 0;
static float g_worldTime = 0.0f;
static float g_shake = 0.0f;

static inline int roomIndex(int gx, int gy) { return gy * ROOM_GRID + gx; }

static inline bool inMap(int tx, int ty) {
    return tx >= 0 && tx < MAP_W && ty >= 0 && ty < MAP_H;
}

static inline uint8_t tileAt(int tx, int ty) {
    if (!inMap(tx, ty)) return T_VOID;
    return g_tiles[ty][tx];
}

static bool spikesExtended() {
    float p = fmodf(g_worldTime, 3.0f);
    return p > 0.7f && p < 1.8f;
}

static bool isGateLockedTile(int tx, int ty) {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; ++d) {
        int nx = tx + dx[d], ny = ty + dy[d];
        if (!inMap(nx, ny)) continue;
        int r = g_roomMap[ny][nx];
        if (r >= 0 && g_rooms[r].state == RS_ACTIVE) return true;
    }
    return false;
}

static bool isWalkableTile(int tx, int ty) {
    if (!inMap(tx, ty)) return false;
    uint8_t t = g_tiles[ty][tx];
    if (t == T_VOID || t == T_WALL) return false;
    if (t == T_GATE && isGateLockedTile(tx, ty)) return false;
    return true;
}

static bool tileBlocked(int tx, int ty) {
    return !isWalkableTile(tx, ty);
}

static bool circleBlocked(float x, float y, float r) {
    int tx0 = (int)floorf((x - r) / TILE_SIZE);
    int tx1 = (int)floorf((x + r) / TILE_SIZE);
    int ty0 = (int)floorf((y - r) / TILE_SIZE);
    int ty1 = (int)floorf((y + r) / TILE_SIZE);
    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (tileBlocked(tx, ty)) return true;
        }
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* Pool spawning helpers                                               */
/* ------------------------------------------------------------------ */
static Enemy *spawnEnemy(int type, float x, float y, int room) {
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (g_enemies[i].active) continue;
        Enemy &e = g_enemies[i];
        memset(&e, 0, sizeof(Enemy));
        e.active = 1;
        e.type = (uint8_t)type;
        e.room = (int8_t)room;
        e.x = x; e.y = y;
        e.anim = rngRange(0.0f, 6.28f);
        float f = (float)g_floor;
        switch (type) {
            case ET_SHOOTER:
                e.hp = e.maxHp = 5.0f + f * 1.6f; e.radius = 7.0f;
                e.timer = rngRange(0.7f, 1.6f); e.phase = 0; break;
            case ET_SPEAR:
                e.hp = e.maxHp = 6.0f + f * 2.0f; e.radius = 8.0f;
                e.timer = rngRange(0.4f, 1.1f); e.phase = 0; break;
            case ET_BOAR:
                e.hp = e.maxHp = 8.0f + f * 2.2f; e.radius = 9.0f;
                e.timer = rngRange(0.5f, 1.4f); e.phase = 0; break;
            case ET_TURRET:
                e.hp = e.maxHp = 10.0f + f * 2.4f; e.radius = 9.0f;
                e.timer = rngRange(0.8f, 1.8f); e.phase = 0; break;
            case ET_SHAMAN:
                e.hp = e.maxHp = 7.0f + f * 1.7f; e.radius = 8.0f;
                e.timer = rngRange(0.8f, 1.6f); e.phase = 0; break;
            case ET_BOSS_SLIME:
                e.hp = e.maxHp = 115.0f + f * 42.0f; e.radius = 27.0f;
                e.isBoss = 1; e.timer = 1.2f; e.phase = 0; e.charging = false; break;
            case ET_BOSS_KNIGHT:
                e.hp = e.maxHp = 145.0f + f * 50.0f; e.radius = 22.0f;
                e.isBoss = 1; e.timer = 1.0f; e.phase = 0; e.charging = false; break;
            default: break;
        }
        return &e;
    }
    return 0;
}

static Bullet *spawnBullet(bool fromPlayer, int visual, float x, float y,
                           float vx, float vy, float radius, float damage,
                           float life, float burn = 0.0f, bool crit = false) {
    for (int i = 0; i < MAX_BULLETS; ++i) {
        if (g_bullets[i].active) continue;
        Bullet &b = g_bullets[i];
        b.active = 1;
        b.fromPlayer = fromPlayer;
        b.visual = (uint8_t)visual;
        b.crit = crit;
        b.x = x; b.y = y; b.vx = vx; b.vy = vy;
        b.radius = radius; b.damage = damage; b.life = life;
        b.burn = burn; b.pierce = 0;
        return &b;
    }
    return 0;
}

static Bullet *spawnEnemyBullet(int visual, float x, float y, float vx, float vy,
                                float radius, float damage) {
    return spawnBullet(false, visual, x, y, vx, vy, radius, damage, 4.5f, 0.0f, false);
}

static Pickup *spawnPickup(int type, float x, float y, int weaponId = -1, int amount = 1) {
    for (int i = 0; i < MAX_PICKUPS; ++i) {
        if (g_pickups[i].active) continue;
        Pickup &p = g_pickups[i];
        memset(&p, 0, sizeof(Pickup));
        p.active = 1;
        p.type = (uint8_t)type;
        p.weaponId = (int16_t)weaponId;
        p.amount = amount;
        p.x = x; p.y = y;
        float ang = rngRange(0.0f, 6.2831853f);
        float spd = rngRange(20.0f, 65.0f);
        p.vx = cosf(ang) * spd;
        p.vy = sinf(ang) * spd;
        p.life = 22.0f;
        p.age = 0.0f;
        p.bob = rngRange(0.0f, 6.28f);
        return &p;
    }
    return 0;
}

static Chest *spawnChest(float x, float y, bool golden, int weaponId) {
    for (int i = 0; i < MAX_CHESTS; ++i) {
        if (g_chests[i].active) continue;
        Chest &c = g_chests[i];
        memset(&c, 0, sizeof(Chest));
        c.active = 1;
        c.golden = golden ? 1 : 0;
        c.weaponId = (int16_t)weaponId;
        c.x = x; c.y = y;
        return &c;
    }
    return 0;
}

static Breakable *spawnBreakable(int kind, float x, float y) {
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        if (g_breakables[i].active) continue;
        Breakable &b = g_breakables[i];
        memset(&b, 0, sizeof(Breakable));
        b.active = 1;
        b.kind = (uint8_t)kind;
        b.hp = (kind == BK_BARREL) ? 2 : 3;
        b.x = x; b.y = y;
        return &b;
    }
    return 0;
}

static Particle *spawnParticle(int kind, float x, float y, float vx, float vy,
                               float life, float size, uint32_t color, float gravity = 0.0f) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        if (g_particles[i].active) continue;
        Particle &p = g_particles[i];
        p.active = 1;
        p.kind = (uint8_t)kind;
        p.x = x; p.y = y; p.vx = vx; p.vy = vy;
        p.life = life; p.maxLife = life;
        p.size = size; p.gravity = gravity;
        p.color = color;
        return &p;
    }
    return 0;
}

static void spawnBurst(float x, float y, int count, uint32_t color,
                       float speedMin, float speedMax, float size, float life) {
    for (int i = 0; i < count; ++i) {
        float a = rngRange(0.0f, 6.2831853f);
        float s = rngRange(speedMin, speedMax);
        spawnParticle(0, x, y, cosf(a) * s, sinf(a) * s,
                      life * rngRange(0.6f, 1.2f), size, color, 140.0f);
    }
}

static void spawnSlash(float x, float y, float angle, float radius, float halfArc,
                       float life, uint32_t color, bool crit) {
    for (int i = 0; i < MAX_SLASHES; ++i) {
        if (g_slashes[i].active) continue;
        Slash &s = g_slashes[i];
        s.active = 1;
        s.x = x; s.y = y; s.angle = angle; s.radius = radius;
        s.halfArc = halfArc; s.life = life; s.maxLife = life;
        s.color = color; s.crit = crit;
        return;
    }
}

static void spawnBeam(float x0, float y0, float x1, float y1, float width,
                      float life, uint32_t color) {
    for (int i = 0; i < MAX_BEAMS; ++i) {
        if (g_beams[i].active) continue;
        Beam &b = g_beams[i];
        b.active = 1;
        b.x0 = x0; b.y0 = y0; b.x1 = x1; b.y1 = y1;
        b.life = life; b.maxLife = life;
        b.width = width; b.color = color;
        return;
    }
}

static int randomWeaponId() {
    return rngInt(WEAPON_COUNT);
}

static int countRoomEnemies(int roomIdx) {
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (g_enemies[i].active && g_enemies[i].room == roomIdx) n++;
    }
    return n;
}

static void clearEntities() {
    memset(g_enemies, 0, sizeof(g_enemies));
    memset(g_bullets, 0, sizeof(g_bullets));
    memset(g_pickups, 0, sizeof(g_pickups));
    memset(g_chests, 0, sizeof(g_chests));
    memset(g_breakables, 0, sizeof(g_breakables));
    memset(g_particles, 0, sizeof(g_particles));
    memset(g_beams, 0, sizeof(g_beams));
    memset(g_slashes, 0, sizeof(g_slashes));
}

/* ------------------------------------------------------------------ */
/* Floor generation                                                    */
/* ------------------------------------------------------------------ */
static void carveRoomTiles(Room &r, int idx) {
    int x0 = r.x0, y0 = r.y0;
    for (int ty = y0 - 1; ty <= y0 + ROOM_FLOOR_H; ++ty) {
        for (int tx = x0 - 1; tx <= x0 + ROOM_FLOOR_W; ++tx) {
            if (!inMap(tx, ty)) continue;
            g_tiles[ty][tx] = T_WALL;
            g_roomMap[ty][tx] = (int8_t)idx;
        }
    }
    for (int ty = y0; ty < y0 + ROOM_FLOOR_H; ++ty) {
        for (int tx = x0; tx < x0 + ROOM_FLOOR_W; ++tx) {
            int roll = rngInt(100);
            uint8_t t = T_FLOOR;
            if (r.type == RT_START) {
                t = T_FLOOR_DARK;
            } else if (r.type == RT_GOLD) {
                t = (roll < 65) ? T_FLOOR_DARK : T_FLOOR_MOSS;
            } else if (r.type == RT_BOSS) {
                t = (roll < 55) ? T_FLOOR_DARK : ((roll < 75) ? T_FLOOR_CRACK : T_FLOOR);
            } else {
                if (roll < 12) t = T_FLOOR_MOSS;
                else if (roll < 24) t = T_FLOOR_CRACK;
                else t = T_FLOOR;
            }
            g_tiles[ty][tx] = t;
            g_roomMap[ty][tx] = (int8_t)idx;
        }
    }
}

static void carveHorizontalCorridor(Room &a, Room &b) {
    int yBase = a.y0;
    int xStart = a.x0 + ROOM_FLOOR_W;      /* gate tile on room A side */
    int xEnd = b.x0 - 1;                   /* gate tile on room B side */
    for (int row = 3; row <= 4; ++row) {
        int ty = yBase + row;
        for (int tx = xStart; tx <= xEnd; ++tx) {
            if (!inMap(tx, ty)) continue;
            g_roomMap[ty][tx] = -1;
            if (tx == xStart || tx == xEnd) {
                g_tiles[ty][tx] = T_GATE;
            } else if (tx == xStart + 1 || tx == xEnd - 1) {
                g_tiles[ty][tx] = T_SPIKE;
            } else {
                g_tiles[ty][tx] = T_CORRIDOR;
            }
        }
    }
}

static void carveVerticalCorridor(Room &a, Room &b) {
    int xBase = a.x0;
    int yStart = a.y0 + ROOM_FLOOR_H;      /* gate tile on room A side */
    int yEnd = b.y0 - 1;                   /* gate tile on room B side */
    for (int col = 5; col <= 6; ++col) {
        int tx = xBase + col;
        for (int ty = yStart; ty <= yEnd; ++ty) {
            if (!inMap(tx, ty)) continue;
            g_roomMap[ty][tx] = -1;
            if (ty == yStart || ty == yEnd) {
                g_tiles[ty][tx] = T_GATE;
            } else if (ty == yStart + 1 || ty == yEnd - 1) {
                g_tiles[ty][tx] = T_SPIKE;
            } else {
                g_tiles[ty][tx] = T_CORRIDOR;
            }
        }
    }
}

static void placeRoomProps(Room &r) {
    auto tryPlace = [&](int kind, int count) -> void {
        for (int i = 0; i < count; ++i) {
            for (int attempt = 0; attempt < 12; ++attempt) {
                int tx = r.x0 + 2 + rngInt(ROOM_FLOOR_W - 4);
                int ty = r.y0 + 2 + rngInt(ROOM_FLOOR_H - 4);
                float px = tx * TILE_SIZE + 8.0f;
                float py = ty * TILE_SIZE + 8.0f;
                if (fabsf(px - r.cx) < 44.0f && fabsf(py - r.cy) < 44.0f) continue;
                bool clash = false;
                for (int k = 0; k < MAX_BREAKABLES; ++k) {
                    if (!g_breakables[k].active) continue;
                    if (fabsf(g_breakables[k].x - px) < 22.0f &&
                        fabsf(g_breakables[k].y - py) < 22.0f) { clash = true; break; }
                }
                for (int k = 0; k < MAX_CHESTS && !clash; ++k) {
                    if (!g_chests[k].active) continue;
                    if (fabsf(g_chests[k].x - px) < 26.0f &&
                        fabsf(g_chests[k].y - py) < 26.0f) { clash = true; break; }
                }
                if (clash) continue;
                spawnBreakable(kind, px, py);
                break;
            }
        }
    };
    if (r.type == RT_START) {
        spawnBreakable(BK_CRATE, (r.x0 + 1) * TILE_SIZE + 8.0f, (r.y0 + 1) * TILE_SIZE + 8.0f);
        spawnBreakable(BK_BARREL, (r.x0 + ROOM_FLOOR_W - 2) * TILE_SIZE + 8.0f,
                       (r.y0 + ROOM_FLOOR_H - 2) * TILE_SIZE + 8.0f);
        return;
    }
    tryPlace(BK_BARREL, 1 + rngInt(3));
    tryPlace(BK_CRATE, rngInt(3));
    if (r.type == RT_GOLD) {
        spawnChest(r.cx, r.cy, true, randomWeaponId());
    }
}

static void generateFloor(int floorNum) {
    memset(g_tiles, 0, sizeof(g_tiles));
    memset(g_roomMap, 0xFF, sizeof(g_roomMap));
    memset(g_rooms, 0, sizeof(g_rooms));
    memset(g_mapH, 0, sizeof(g_mapH));
    memset(g_mapV, 0, sizeof(g_mapV));
    clearEntities();

    /* Grow a connected tree of 7 rooms starting from the center. */
    bool used[ROOM_GRID][ROOM_GRID];
    memset(used, 0, sizeof(used));
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    int cells[ROOM_GRID * ROOM_GRID][2];
    int count = 0;
    int sx = 2, sy = 2;
    used[sy][sx] = true;
    cells[count][0] = sx; cells[count][1] = sy; count++;
    int guard = 0;
    while (count < 7 && guard++ < 600) {
        int pick = rngInt(count);
        int cx = cells[pick][0], cy = cells[pick][1];
        int d = rngInt(4);
        int nx = cx + dx[d], ny = cy + dy[d];
        if (nx < 0 || nx >= ROOM_GRID || ny < 0 || ny >= ROOM_GRID) continue;
        if (used[ny][nx]) continue;
        used[ny][nx] = true;
        cells[count][0] = nx; cells[count][1] = ny; count++;
        if (d == 0) g_mapH[cy][cx] = 1;
        else if (d == 1) g_mapH[cy][nx] = 1;
        else if (d == 2) g_mapV[cy][cx] = 1;
        else g_mapV[ny][cx] = 1;
    }

    /* BFS distances from start across the tree edges. */
    int dist[ROOM_GRID * ROOM_GRID];
    for (int i = 0; i < ROOM_GRID * ROOM_GRID; ++i) dist[i] = -1;
    int queue[ROOM_GRID * ROOM_GRID];
    int qh = 0, qt = 0;
    int startIdx = roomIndex(sx, sy);
    dist[startIdx] = 0;
    queue[qt++] = startIdx;
    while (qh < qt) {
        int cur = queue[qh++];
        int gx = cur % ROOM_GRID, gy = cur / ROOM_GRID;
        int nb[4][2]; int nn = 0;
        if (gx + 1 < ROOM_GRID && g_mapH[gy][gx]) { nb[nn][0] = gx + 1; nb[nn][1] = gy; nn++; }
        if (gx - 1 >= 0 && g_mapH[gy][gx - 1]) { nb[nn][0] = gx - 1; nb[nn][1] = gy; nn++; }
        if (gy + 1 < ROOM_GRID && g_mapV[gy][gx]) { nb[nn][0] = gx; nb[nn][1] = gy + 1; nn++; }
        if (gy - 1 >= 0 && g_mapV[gy - 1][gx]) { nb[nn][0] = gx; nb[nn][1] = gy - 1; nn++; }
        for (int k = 0; k < nn; ++k) {
            int ni = roomIndex(nb[k][0], nb[k][1]);
            if (dist[ni] < 0) { dist[ni] = dist[cur] + 1; queue[qt++] = ni; }
        }
    }

    int bossCell = -1, goldCell = -1;
    int best = -1;
    for (int i = 0; i < count; ++i) {
        int idx = roomIndex(cells[i][0], cells[i][1]);
        if (idx == startIdx) continue;
        if (dist[idx] > best) { best = dist[idx]; bossCell = idx; }
    }
    best = -1;
    for (int i = 0; i < count; ++i) {
        int idx = roomIndex(cells[i][0], cells[i][1]);
        if (idx == startIdx || idx == bossCell) continue;
        if (dist[idx] > best) { best = dist[idx]; goldCell = idx; }
    }

    /* Register rooms. */
    for (int i = 0; i < count; ++i) {
        int gx = cells[i][0], gy = cells[i][1];
        Room &r = g_rooms[roomIndex(gx, gy)];
        r.exists = 1;
        r.gx = (int8_t)gx; r.gy = (int8_t)gy;
        r.x0 = (int16_t)(gx * ROOM_PITCH_X + 1);
        r.y0 = (int16_t)(gy * ROOM_PITCH_Y + 1);
        r.cx = (float)((r.x0 + ROOM_FLOOR_W / 2) * TILE_SIZE);
        r.cy = (float)((r.y0 + ROOM_FLOOR_H / 2) * TILE_SIZE);
        int idx = roomIndex(gx, gy);
        if (idx == startIdx) r.type = RT_START;
        else if (idx == bossCell) r.type = RT_BOSS;
        else if (idx == goldCell) r.type = RT_GOLD;
        else r.type = RT_COMBAT;
        r.state = (r.type == RT_START || r.type == RT_GOLD) ? RS_CLEARED : RS_IDLE;
        r.wavesTotal = (r.type == RT_BOSS) ? 1 : (2 + ((gx + gy + floorNum) % 2));
        r.visited = (r.type == RT_START) ? 1 : 0;
    }

    /* Carve rooms first, then corridors. */
    for (int i = 0; i < count; ++i) {
        int idx = roomIndex(cells[i][0], cells[i][1]);
        carveRoomTiles(g_rooms[idx], idx);
    }
    for (int gy = 0; gy < ROOM_GRID; ++gy) {
        for (int gx = 0; gx < ROOM_GRID; ++gx) {
            if (g_mapH[gy][gx] && gx + 1 < ROOM_GRID) {
                carveHorizontalCorridor(g_rooms[roomIndex(gx, gy)], g_rooms[roomIndex(gx + 1, gy)]);
            }
            if (g_mapV[gy][gx] && gy + 1 < ROOM_GRID) {
                carveVerticalCorridor(g_rooms[roomIndex(gx, gy)], g_rooms[roomIndex(gx, gy + 1)]);
            }
        }
    }
    for (int i = 0; i < count; ++i) {
        int idx = roomIndex(cells[i][0], cells[i][1]);
        placeRoomProps(g_rooms[idx]);
    }
}
