#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <libmc.h>
#include <dma.h>
#include <graph.h>
#include <draw.h>
#include <packet.h>
#include <gs_psm.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_MAP_W 32
#define MAX_MAP_H 32
#define VIEW_W 19
#define VIEW_H 12
#define TILE_PX 32
#define MAX_UNITS 32
#define MAX_CITIES 16
#define NUM_TECHS 6
#define NUM_CIVS 4

// Civilization IDs
#define CIV_ROME    0
#define CIV_GREECE  1
#define CIV_VIKINGS 2
#define CIV_EGYPT   3

// Unit Types: 1=Settler, 2=Warrior, 3=Archer, 4=Catapult
#define UNIT_SETTLER  1
#define UNIT_WARRIOR  2
#define UNIT_ARCHER   3
#define UNIT_CATAPULT 4

// Fog of War states
#define FOG_UNEXPLORED 0
#define FOG_EXPLORED   1
#define FOG_VISIBLE    2

const char *civ_names[NUM_CIVS] = { "ROME", "GREECE", "VIKINGS", "EGYPT" };

const char *civ_titles[NUM_CIVS] = {
    "1. ROME    (LEGION)",
    "2. GREECE  (ACADEMY)",
    "3. VIKINGS (RAIDERS)",
    "4. EGYPT   (BUILDERS)"
};

const char *civ_bonus1[NUM_CIVS] = {
    "+1 WARRIOR ATK & +1 HP",
    "+3 SCIENCE PER CITY/TRN",
    "STARTS W/ SAILING TECH",
    "+3 PROD PER CITY/TURN"
};

const char *civ_bonus2[NUM_CIVS] = {
    "+1 PROD PER CITY/TURN",
    "+2 EXTRA LIB SCIENCE",
    "+4 STARTING PROD & +1 ATK",
    "SETTLERS 8P & +1 CITY DEF"
};

const char *map_size_names[3] = {
    "SMALL  (16X16)",
    "MEDIUM (24X24)",
    "LARGE  (32X32)"
};

const uint8_t map_dims[3] = { 16, 24, 32 };

// 8x8 1bpp font bitmaps
const uint8_t font_1bpp[48][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 0: space
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00}, // 1: A
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, // 2: B
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, // 3: C
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, // 4: D
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00}, // 5: E
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00}, // 6: F
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00}, // 7: G
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // 8: H
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 9: I
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00}, // 10: J
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, // 11: K
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, // 12: L
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, // 13: M
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, // 14: N
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 15: O
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, // 16: P
    {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x06,0x00}, // 17: Q
    {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00}, // 18: R
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00}, // 19: S
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, // 20: T
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 21: U
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, // 22: V
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // 23: W
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, // 24: X
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00}, // 25: Y
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, // 26: Z
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 27: 0
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 28: 1
    {0x3C,0x66,0x06,0x0C,0x18,0x30,0x7E,0x00}, // 29: 2
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 30: 3
    {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, // 31: 4
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 32: 5
    {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 33: 6
    {0x7E,0x66,0x0C,0x18,0x18,0x18,0x18,0x00}, // 34: 7
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 35: 8
    {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}, // 36: 9
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, // 37: :
    {0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x00}, // 38: >
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, // 39: =
    {0x00,0x66,0x3C,0x7E,0x3C,0x66,0x00,0x00}, // 40: *
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, // 41: (
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00}, // 42: )
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // 43: +
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, // 44: -
    {0x06,0x06,0x0C,0x18,0x30,0x60,0x60,0x00}, // 45: /
    {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00}, // 46: !
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}  // 47: .
};

// 16x16 ASCII Pixel Art (Entry 0 = Textured Fog Clouds)
const char *terrain_art[8][16] = {
    {
        "..1111..........",".1222211...111..","122222221.12221.",".1222221.1222221",
        "..11111..122221.","..3..3....1111..","................",".......11111....",
        "......1222221...","..11.122222221..",".122122222221...","122222221111....",
        ".1222221....3..3","..11111.........","................","...3........3..."
    },
    {
        "1...............","................","....2...........","...121..........",
        "................","................","............2...","...........121..",
        "................","................","..2.............",".121............",
        "................","................","..........2.....",".........121...."
    },
    {
        "....3......3....","...323....323...","..32123..32123..",".32111233211123.",
        "3211111221111123",".333333..333333.","...33......33...","...33..33..33...",
        "......3223......",".....321123.....","....32111123....","...3211111123...",
        "..321111111123..","...3333333333...","......3333......","......3333......"
    },
    {
        ".......33.......","......3223......",".....322223.....","....32211223....",
        "...3211331123...","..311133331113..",".31113333331113.","3111333333331113",
        "...33......33...","..3223....3223..",".321123..321123.","3113311331133113",
        "1133331113333111","1333333133333311","3333333333333333","3333333333333333"
    },
    {
        "................","..222......222..",".21112....21112.","................",
        "................","......2222......",".....211112.....","................",
        "................",".2222......2222.","211112....21112.","................",
        "................",".....222222.....","....21111112....","................"
    },
    {
        "......3223......","......3223......","..33..3113..33..",".3223.3113.3223.",
        ".31133333333113.",".31111122111113.",".31331122113313.",".31331111113313.",
        "3311111111111133","3111113333111113","3133113223113313","3133113223113313",
        "3111113223111113","3111113333111113","3333333333333333","................"
    },
    {
        ".33..........33.","323....33....323","313...3223...313","3133..3113..3313",
        "3111333113331113","3111111111111113",".31331122113313.",".31331122113313.",
        ".31111111111113.","3311113333111133","3111113223111113","3133113223113313",
        "3111113223111113","3111113333111113","3333333333333333","................"
    },
    {
        "................","..333333333333..",".32222222222223.","3211111111111123",
        "3333333333333333","..3213....3123..","..3213....3123..","..3213.33.3123..",
        "..321332233123..","..321331133123..","..3213....3123..",".333333..333333.",
        "3222222332222223","3333333333333333","................","................"
    }
};

const char *sprite_art[6][16] = {
    {
        "333333....333333","322223....322223","323333....333323","323..........323",
        "323..........323","333..........333","................","................",
        "................","................","333..........333","323..........323",
        "323..........323","323333....333323","322223....322223","333333....333333"
    },
    {
        "......3333......",".....322223.....","....32222223....","....32211223....",
        "....32111123....","...3333333333...","..311111111113..","..312211112213..",
        "..311111111113..","..333333333333..","...3223..3223...","...3223..3223...",
        "....33....33....","................","................","................"
    },
    {
        "......3333......",".....322223.....",".....313313.....","......3113......",
        "..33.311113.33..",".32233122133223.",".32133111133123.",".32133111133123.",
        "..33..3113..33..",".....313313.....",".....313313.....","....32233223....",
        "....333..333....","................","................","................"
    },
    {
        ".....3333.......","....322223..33..","....313313.323..",".....3113.323...",
        "....31111323....","...312211323....","...311111323....","....31111323....",
        ".....3113.323...","....313313.323..","....313313..33..","...32233223.....",
        "...333..333.....","................","................","................"
    },
    {
        "..........3333..",".........322223.","........32211223",".......33333333.",
        "......3113......",".....3113..33...","....3113..3113..","..3333333331133.",
        ".311111111111113",".312211111122113",".333333333333333","..3223....3223..",
        "..3213....3213..","...33......33...","................","................"
    },
    {
        "..33........33..",".323..3333..323.",".313.311113.313.","..333132231333..",
        "....31111113....",".33331211213333.","3222311111132223","3212311111132123",
        ".333..3113..333.",".....313313.....","....31133113....","...3223..3223...",
        "...333....333...","................","................","................"
    }
};

const uint16_t tech_costs[NUM_TECHS] = { 15, 25, 30, 40, 55, 80 };
const char *tech_names[NUM_TECHS] = {
    "1. ARCHERY (15S)",
    "2. SAILING (25S)",
    "3. MASONRY (30S)",
    "4. IRONWRK (40S)",
    "5. MATH    (55S)",
    "6. SCI WIN (80S)"
};
const char *tech_descs[NUM_TECHS] = {
    "UNLOCKS RANGED ARCHER",
    "UNITS CROSS WATER TILES",
    "+2 PROD/TRN & CITY DEF",
    "+1 ATK & +1 HP ALL UNITS",
    "CATAPULT SIEGE & +6 LIB",
    "LAUNCH SPACE VICTORY!"
};

typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves;
} Unit;

typedef struct {
    uint8_t active, owner, x, y, has_library;
} City;

typedef struct {
    char magic[8];
    uint8_t map_size_idx;
    uint8_t cur_map_w;
    uint8_t cur_map_h;
    uint8_t cur_x;
    uint8_t cur_y;
    uint16_t turn;
    uint16_t prod;
    uint16_t science;
    uint16_t ai_prod;
    uint8_t player_civ;
    uint8_t ai_civ;
    uint8_t tech_unlocked;
    uint8_t hard_mode;
    uint32_t rng_state;
    uint8_t world[MAX_MAP_H][MAX_MAP_W];
    uint8_t fog[MAX_MAP_H][MAX_MAP_W];
    Unit units[MAX_UNITS];
    City cities[MAX_CITIES];
    uint32_t checksum;
} SaveData;

uint8_t world[MAX_MAP_H][MAX_MAP_W];
uint8_t fog[3][MAX_MAP_H][MAX_MAP_W]; // fog[1] = P1, fog[2] = P2
Unit units[MAX_UNITS];
City cities[MAX_CITIES];

uint8_t map_size_idx = 0;
uint8_t cur_map_w = 16;
uint8_t cur_map_h = 16;

uint8_t cur_x[3] = { 0, 2, 13 };
uint8_t cur_y[3] = { 0, 3, 11 };
uint8_t cam_x = 0, cam_y = 0;
int8_t selected_unit = -1;
uint16_t turn = 1;
uint16_t prod[3] = { 0, 6, 6 };
uint16_t science[3] = { 0, 4, 4 };
uint8_t tech_unlocked[3] = { 0, 0, 0 };

uint8_t civ_choice[3] = { 0, CIV_ROME, CIV_VIKINGS };
uint8_t hard_mode = 0;
uint8_t two_player_mode = 0;
uint8_t active_player = 1;
// ui_mode: 0=Map, 1=Tech, 2=City, 3=Title, 4=Help, 5=CivSelect, 6=GameSetup, 7=PauseMenu
uint8_t ui_mode = 3;
uint8_t menu_idx = 0;
uint8_t tech_scroll = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;
uint8_t event_msg = 0;

uint8_t has_save_file = 0;
uint8_t saved_civ_preview = 0;
uint8_t saved_size_preview = 0;
uint16_t saved_turn_preview = 1;

uint32_t rng_state = 0x12345678u;

// PS2 GS Buffers & DualShock Pad Buffers
framebuffer_t fb[2];
zbuffer_t zb;
packet_t *pkt_buf[2];
int ctx = 0;
static char padBuf[2][256] __attribute__((aligned(64)));
uint32_t old_pad[2] = { 0, 0 };

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

uint32_t next_rand(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x ? x : 0x9E3779B9u;
    return rng_state;
}

uint8_t rand_range(uint8_t max_val) {
    return (uint8_t)(next_rand() % max_val);
}

// =========================================================================
// PS2 GS PRIMITIVE DRAWING HELPERS (640x448 NTSC)
// =========================================================================
uint32_t rgba32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return ((uint32_t)a << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

qword_t *draw_rect_q(qword_t *q, int x, int y, int w, int h, uint32_t col) {
    uint8_t r = col & 0xFF;
    uint8_t g = (col >> 8) & 0xFF;
    uint8_t b = (col >> 16) & 0xFF;
    uint8_t a = (col >> 24) & 0xFF;

    PACK_GIFTAG(q, GIF_SET_TAG(4, 0, 0, 0, 0, 1), GIF_REG_AD);
    q++;
    PACK_GIFTAG(q, GS_SET_PRIM(GS_PRIM_SPRITE, 0, 0, 0, 1, 0, 0, 0, 0), GS_REG_PRIM);
    q++;
    PACK_GIFTAG(q, GS_SET_RGBAQ(r, g, b, a, 0), GS_REG_RGBAQ);
    q++;
    PACK_GIFTAG(q, GS_SET_XYZ((2048 - 320 + x) << 4, (2048 - 224 + y) << 4, 0), GS_REG_XYZ2);
    q++;
    PACK_GIFTAG(q, GS_SET_XYZ((2048 - 320 + x + w) << 4, (2048 - 224 + y + h) << 4, 0), GS_REG_XYZ2);
    q++;
    return q;
}

qword_t *draw_char_q(qword_t *q, int sx, int sy, char c, int scale, uint32_t col) {
    uint8_t idx = 0;
    if (c >= 'A' && c <= 'Z') idx = (uint8_t)(c - 'A' + 1);
    else if (c >= 'a' && c <= 'z') idx = (uint8_t)(c - 'a' + 1);
    else if (c >= '0' && c <= '9') idx = (uint8_t)(c - '0' + 27);
    else if (c == ':') idx = 37;
    else if (c == '>') idx = 38;
    else if (c == '=') idx = 39;
    else if (c == '*') idx = 40;
    else if (c == '(') idx = 41;
    else if (c == ')') idx = 42;
    else if (c == '+') idx = 43;
    else if (c == '-') idx = 44;
    else if (c == '/') idx = 45;
    else if (c == '!') idx = 46;
    else if (c == '.') idx = 47;
    if (idx == 0) return q;

    int row, col_b;
    for (row = 0; row < 8; row++) {
        uint8_t bits = font_1bpp[idx][row];
        if (!bits) continue;
        for (col_b = 0; col_b < 8; col_b++) {
            if ((bits >> (7 - col_b)) & 1) {
                q = draw_rect_q(q, sx + col_b * scale, sy + row * scale, scale, scale, col);
            }
        }
    }
    return q;
}

qword_t *draw_text_q(qword_t *q, int sx, int sy, const char *str, int scale, uint32_t col) {
    while (*str) {
        q = draw_char_q(q, sx, sy, *str++, scale, col);
        sx += 8 * scale;
    }
    return q;
}

qword_t *draw_art16_q(qword_t *q, int sx, int sy, const char *art[16], const uint32_t pal[4], int draw_bg) {
    int row, col;
    if (draw_bg) {
        q = draw_rect_q(q, sx, sy, 32, 32, pal[0]);
    }
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 16; col++) {
            char ch = art[row][col];
            if (ch == '.') continue;
            uint8_t c_idx = (ch == '1') ? 1 : ((ch == '2') ? 2 : 3);
            q = draw_rect_q(q, sx + col * 2, sy + row * 2, 2, 2, pal[c_idx]);
        }
    }
    return q;
}

// =========================================================================
// PS2 MEMORY CARD SAVE / LOAD (mc0:/POCKETCIV/SAVE.BIN)
// =========================================================================
uint32_t compute_save_checksum(const SaveData *sd) {
    const uint8_t *p = (const uint8_t *)sd;
    uint32_t len = sizeof(SaveData) - sizeof(uint32_t);
    uint32_t sum = 0x5A17C0DEu;
    uint32_t i;
    for (i = 0; i < len; i++) {
        sum = ((sum << 5) | (sum >> 27)) ^ (uint32_t)p[i];
    }
    return sum;
}

uint8_t check_save_exists(void) {
    SaveData sd;
    int fd, ret;
    mcOpen(0, 0, "POCKETCIV/SAVE.BIN", 1);
    mcSync(0, NULL, &fd);
    if (fd < 0) {
        has_save_file = 0;
        return 0;
    }
    mcRead(fd, &sd, sizeof(SaveData));
    mcSync(0, NULL, &ret);
    mcClose(fd);
    mcSync(0, NULL, &ret);

    if (sd.magic[0] != 'P' || sd.magic[1] != 'C' || sd.magic[2] != 'I' ||
        sd.magic[3] != 'V' || sd.magic[4] != '2' || sd.magic[5] != '6') {
        has_save_file = 0;
        return 0;
    }
    if (compute_save_checksum(&sd) != sd.checksum) {
        has_save_file = 0;
        return 0;
    }
    has_save_file = 1;
    saved_civ_preview = sd.player_civ;
    saved_size_preview = sd.map_size_idx;
    saved_turn_preview = sd.turn;
    return 1;
}

void save_game_to_mc(void) {
    if (two_player_mode) return;
    SaveData sd;
    uint16_t x, y, i;
    int fd, ret;

    sd.magic[0] = 'P'; sd.magic[1] = 'C'; sd.magic[2] = 'I'; sd.magic[3] = 'V';
    sd.magic[4] = '2'; sd.magic[5] = '6'; sd.magic[6] = 0;   sd.magic[7] = 0;
    sd.map_size_idx = map_size_idx;
    sd.cur_map_w = cur_map_w;
    sd.cur_map_h = cur_map_h;
    sd.cur_x = cur_x[1];
    sd.cur_y = cur_y[1];
    sd.turn = turn;
    sd.prod = prod[1];
    sd.science = science[1];
    sd.ai_prod = prod[2];
    sd.player_civ = civ_choice[1];
    sd.ai_civ = civ_choice[2];
    sd.tech_unlocked = tech_unlocked[1];
    sd.hard_mode = hard_mode;
    sd.rng_state = rng_state;

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            sd.world[y][x] = world[y][x];
            sd.fog[y][x] = fog[1][y][x];
        }
    }
    for (i = 0; i < MAX_UNITS; i++) sd.units[i] = units[i];
    for (i = 0; i < MAX_CITIES; i++) sd.cities[i] = cities[i];
    sd.checksum = compute_save_checksum(&sd);

    mcMkDir(0, 0, "POCKETCIV");
    mcSync(0, NULL, &ret);
    mcOpen(0, 0, "POCKETCIV/SAVE.BIN", 0x0200 | 0x0002);
    mcSync(0, NULL, &fd);
    if (fd >= 0) {
        mcWrite(fd, &sd, sizeof(SaveData));
        mcSync(0, NULL, &ret);
        mcClose(fd);
        mcSync(0, NULL, &ret);
    }
    check_save_exists();
}

uint8_t load_game_from_mc(void) {
    SaveData sd;
    uint16_t x, y, i;
    int fd, ret;

    mcOpen(0, 0, "POCKETCIV/SAVE.BIN", 1);
    mcSync(0, NULL, &fd);
    if (fd < 0) return 0;
    mcRead(fd, &sd, sizeof(SaveData));
    mcSync(0, NULL, &ret);
    mcClose(fd);
    mcSync(0, NULL, &ret);

    if (compute_save_checksum(&sd) != sd.checksum) return 0;

    two_player_mode = 0;
    active_player = 1;
    map_size_idx = sd.map_size_idx;
    cur_map_w = sd.cur_map_w;
    cur_map_h = sd.cur_map_h;
    cur_x[1] = sd.cur_x;
    cur_y[1] = sd.cur_y;
    turn = sd.turn;
    prod[1] = sd.prod;
    science[1] = sd.science;
    prod[2] = sd.ai_prod;
    civ_choice[1] = sd.player_civ;
    civ_choice[2] = sd.ai_civ;
    tech_unlocked[1] = sd.tech_unlocked;
    tech_unlocked[2] = 0;
    hard_mode = sd.hard_mode;
    rng_state = sd.rng_state;

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            world[y][x] = sd.world[y][x];
            fog[1][y][x] = sd.fog[y][x];
        }
    }
    for (i = 0; i < MAX_UNITS; i++) units[i] = sd.units[i];
    for (i = 0; i < MAX_CITIES; i++) cities[i] = sd.cities[i];

    selected_unit = -1;
    tech_scroll = 0;
    game_over = 0;
    event_msg = 6;
    ui_mode = 0;
    return 1;
}

// =========================================================================
// CORE 4X GAME LOGIC
// =========================================================================
int8_t unit_at(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].x == x && units[i].y == y) return i;
    }
    return -1;
}

int8_t city_at(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].x == x && cities[i].y == y) return i;
    }
    return -1;
}

uint8_t count_cities(uint8_t owner) {
    uint8_t i, count = 0;
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == owner) count++;
    }
    return count;
}

uint8_t count_units(uint8_t owner, uint8_t type_filter) {
    uint8_t i, count = 0;
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == owner) {
            if (type_filter == 0 || units[i].type == type_filter) count++;
        }
    }
    return count;
}

uint8_t count_adj_terrain(uint8_t cx, uint8_t cy, uint8_t terrain) {
    uint8_t count = 0;
    int8_t dx, dy;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int8_t nx = (int8_t)cx + dx;
            int8_t ny = (int8_t)cy + dy;
            if (nx >= 0 && nx < cur_map_w && ny >= 0 && ny < cur_map_h) {
                if (world[ny][nx] == terrain) count++;
            }
        }
    }
    return count;
}

void clear_landing_zone(uint8_t cx, uint8_t cy) {
    world[cy][cx] = 1;
    if (cx > 1 && world[cy][cx - 1] == 4) world[cy][cx - 1] = 1;
    if (cx + 1 < cur_map_w - 1 && world[cy][cx + 1] == 4) world[cy][cx + 1] = 1;
    if (cy > 1 && world[cy - 1][cx] == 4) world[cy - 1][cx] = 2;
    if (cy + 1 < cur_map_h - 1 && world[cy + 1][cx] == 4) world[cy + 1][cx] = 3;
}

void generate_random_map(void) {
    uint8_t temp[MAX_MAP_H][MAX_MAP_W];
    uint8_t x, y, p;

    rng_state ^= ((uint32_t)anim_timer << 16) ^ (uint32_t)turn;
    if (rng_state == 0) rng_state = 0xA5A51234u;
    next_rand();

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            for (p = 1; p <= 2; p++) fog[p][y][x] = FOG_UNEXPLORED;
            if (x == 0 || y == 0 || x >= cur_map_w - 1 || y >= cur_map_h - 1) {
                world[y][x] = 4;
            } else {
                uint8_t r = rand_range(100);
                if (r < 44) world[y][x] = 1;
                else if (r < 68) world[y][x] = 2;
                else if (r < 81) world[y][x] = 3;
                else world[y][x] = 4;
            }
        }
    }

    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) {
            uint8_t water_n = count_adj_terrain(x, y, 4);
            uint8_t forest_n = count_adj_terrain(x, y, 2);
            if (water_n >= 5) temp[y][x] = 4;
            else if (water_n <= 1 && world[y][x] == 4) temp[y][x] = 1;
            else if (forest_n >= 4 && world[y][x] == 1) temp[y][x] = 2;
            else temp[y][x] = world[y][x];
        }
    }
    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) world[y][x] = temp[y][x];
    }

    uint8_t path_y = 3 + rand_range(cur_map_h - 6);
    for (x = 2; x <= cur_map_w - 3; x++) {
        if (world[path_y][x] == 4) world[path_y][x] = 1;
        if (path_y > 2 && world[path_y - 1][x] == 4) world[path_y - 1][x] = (rand_range(2) == 0) ? 1 : 2;
        if (x > 3 && x < cur_map_w - 4) {
            uint8_t dir = rand_range(3);
            if (dir == 0 && path_y > 3) path_y--;
            else if (dir == 2 && path_y < cur_map_h - 4) path_y++;
        }
    }

    uint8_t path_x = 3 + rand_range(cur_map_w - 6);
    for (y = 2; y <= cur_map_h - 3; y++) {
        if (world[y][path_x] == 4) world[y][path_x] = 1;
        if (y > 3 && y < cur_map_h - 4) {
            uint8_t dir = rand_range(3);
            if (dir == 0 && path_x > 3) path_x--;
            else if (dir == 2 && path_x < cur_map_w - 4) path_x++;
        }
    }

    clear_landing_zone(2, 3);
    world[3][3] = 1;

    uint8_t c1x = cur_map_w - 3;
    uint8_t c1y = cur_map_h - 5;
    clear_landing_zone(c1x, c1y);
    world[c1y - 1][c1x - 1] = 1;

    if (!two_player_mode) {
        uint8_t c2x = cur_map_w - 4;
        uint8_t c2y = 3;
        clear_landing_zone(c2x, c2y);
        world[c2y][c2x - 1] = 1;

        if (map_size_idx >= 1) {
            uint8_t c3x = 4;
            uint8_t c3y = cur_map_h - 4;
            clear_landing_zone(c3x, c3y);
            world[c3y - 1][c3x] = 1;
        }
        if (map_size_idx >= 2) {
            uint8_t c4x = cur_map_w / 2;
            uint8_t c4y = cur_map_h / 2;
            clear_landing_zone(c4x, c4y);
            world[c4y][c4x - 1] = 1;
        }
    }

    uint8_t target_ruins = (map_size_idx == 0) ? 5 : ((map_size_idx == 1) ? 9 : 14);
    uint8_t ruins_placed = 0;
    uint16_t attempts = 0;
    while (ruins_placed < target_ruins && attempts < 300) {
        attempts++;
        uint8_t rx = 1 + rand_range(cur_map_w - 2);
        uint8_t ry = 1 + rand_range(cur_map_h - 2);
        if (world[ry][rx] != 1 && world[ry][rx] != 2) continue;
        if (rx <= 4 && ry <= 4) continue;
        if (iabs((int8_t)rx - (int8_t)c1x) <= 2 && iabs((int8_t)ry - (int8_t)c1y) <= 2) continue;
        world[ry][rx] = 7;
        ruins_placed++;
    }
}

void reveal_area(uint8_t owner, uint8_t cx, uint8_t cy, uint8_t radius) {
    int8_t dx, dy;
    for (dy = -(int8_t)radius; dy <= (int8_t)radius; dy++) {
        for (dx = -(int8_t)radius; dx <= (int8_t)radius; dx++) {
            int8_t nx = (int8_t)cx + dx;
            int8_t ny = (int8_t)cy + dy;
            if (nx >= 0 && nx < cur_map_w && ny >= 0 && ny < cur_map_h) {
                fog[owner][ny][nx] = FOG_VISIBLE;
            }
        }
    }
}

void update_fog_of_war(uint8_t owner) {
    uint8_t x, y, i;
    for (y = 0; y < cur_map_h; y++) {
        for (x = 0; x < cur_map_w; x++) {
            if (fog[owner][y][x] == FOG_VISIBLE) fog[owner][y][x] = FOG_EXPLORED;
        }
    }
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == owner) {
            reveal_area(owner, cities[i].x, cities[i].y, 2);
        }
    }
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == owner) {
            uint8_t sight = (units[i].type == UNIT_ARCHER) ? 2 : 1;
            reveal_area(owner, units[i].x, units[i].y, sight);
        }
    }
}

uint8_t found_city(uint8_t owner, uint8_t x, uint8_t y) {
    uint8_t i;
    if (world[y][x] == 4 || world[y][x] == 5 || world[y][x] == 6) return 0;
    for (i = 0; i < MAX_CITIES; i++) {
        if (!cities[i].active) {
            cities[i].active = 1;
            cities[i].owner = owner;
            cities[i].x = x;
            cities[i].y = y;
            cities[i].has_library = 0;
            world[y][x] = (owner == 1) ? 5 : 6;
            return 1;
        }
    }
    return 0;
}

void spawn_unit(uint8_t owner, uint8_t type, uint8_t x, uint8_t y) {
    uint8_t i;
    uint8_t ociv = civ_choice[owner];
    uint8_t otech = tech_unlocked[owner];
    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) {
            units[i].active = 1;
            units[i].owner = owner;
            units[i].type = type;
            units[i].x = x;
            units[i].y = y;
            units[i].moves = 1;
            if (two_player_mode || owner == 1) {
                uint8_t tech_bonus = (otech >= 4) ? 1 : 0;
                uint8_t rome_bonus = (ociv == CIV_ROME && type == UNIT_WARRIOR) ? 1 : 0;
                if (type == UNIT_SETTLER) units[i].max_hp = 2;
                else if (type == UNIT_WARRIOR) units[i].max_hp = 3 + tech_bonus + rome_bonus;
                else if (type == UNIT_CATAPULT) units[i].max_hp = 3 + tech_bonus;
                else units[i].max_hp = 2 + tech_bonus;
            } else {
                uint8_t ai_rome = (ociv == CIV_ROME && type == UNIT_WARRIOR) ? 1 : 0;
                if (type == UNIT_SETTLER) units[i].max_hp = 2;
                else if (type == UNIT_CATAPULT) units[i].max_hp = 3;
                else units[i].max_hp = (hard_mode ? 3 : 2) + ai_rome;
            }
            units[i].hp = units[i].max_hp;
            break;
        }
    }
}

void start_new_game(uint8_t is_2p) {
    uint8_t i;
    two_player_mode = is_2p;
    cur_map_w = map_dims[map_size_idx];
    cur_map_h = map_dims[map_size_idx];

    generate_random_map();

    if (!two_player_mode) {
        uint8_t offset = 1 + rand_range(NUM_CIVS - 1);
        civ_choice[2] = (civ_choice[1] + offset) % NUM_CIVS;
    }

    for (i = 0; i < MAX_UNITS; i++) units[i].active = 0;
    for (i = 0; i < MAX_CITIES; i++) cities[i].active = 0;

    cur_x[1] = 2; cur_y[1] = 3;
    cur_x[2] = cur_map_w - 3; cur_y[2] = cur_map_h - 5;
    cam_x = 0; cam_y = 0;
    selected_unit = -1;
    menu_idx = 0;
    turn = 1;
    active_player = 1;
    tech_scroll = 0;
    game_over = 0;
    event_msg = 5;
    ui_mode = 0;

    prod[1] = (civ_choice[1] == CIV_VIKINGS) ? 10 : 6;
    science[1] = 4;
    tech_unlocked[1] = (civ_choice[1] == CIV_VIKINGS) ? 2 : 0;

    if (two_player_mode) {
        prod[2] = (civ_choice[2] == CIV_VIKINGS) ? 10 : 6;
        science[2] = 4;
        tech_unlocked[2] = (civ_choice[2] == CIV_VIKINGS) ? 2 : 0;

        spawn_unit(1, UNIT_SETTLER, 2, 3);
        spawn_unit(1, UNIT_WARRIOR, 3, 3);
        spawn_unit(2, UNIT_SETTLER, cur_x[2], cur_y[2]);
        spawn_unit(2, UNIT_WARRIOR, cur_x[2] - 1, cur_y[2] - 1);
        update_fog_of_war(1);
        update_fog_of_war(2);
    } else {
        prod[2] = (civ_choice[2] == CIV_VIKINGS) ? 8 : 4;
        science[2] = 4;
        tech_unlocked[2] = 0;

        uint8_t c1x = cur_map_w - 3, c1y = cur_map_h - 5;
        found_city(2, c1x, c1y);
        spawn_unit(2, UNIT_WARRIOR, c1x - 1, c1y - 1);

        uint8_t c2x = cur_map_w - 4, c2y = 3;
        found_city(2, c2x, c2y);
        spawn_unit(2, UNIT_WARRIOR, c2x - 1, c2y);

        if (map_size_idx >= 1) {
            found_city(2, 4, cur_map_h - 4);
            spawn_unit(2, UNIT_WARRIOR, 4, cur_map_h - 5);
        }
        if (map_size_idx >= 2) {
            found_city(2, cur_map_w / 2, cur_map_h / 2);
            spawn_unit(2, UNIT_WARRIOR, cur_map_w / 2 - 1, cur_map_h / 2);
        }

        spawn_unit(1, UNIT_SETTLER, 2, 3);
        spawn_unit(1, UNIT_WARRIOR, 3, 3);
        update_fog_of_war(1);
    }
}

void collect_income(uint8_t owner) {
    uint8_t i;
    uint8_t civ = civ_choice[owner];
    uint8_t tech = tech_unlocked[owner];
    uint8_t masonry_bonus = (tech >= 3) ? 2 : 0;
    uint8_t civ_prod = (civ == CIV_ROME) ? 1 : ((civ == CIV_EGYPT) ? 3 : 0);
    uint8_t civ_sci = (civ == CIV_GREECE) ? 3 : 0;
    uint8_t lib_sci = ((tech >= 5) ? 6 : 4) + ((civ == CIV_GREECE) ? 2 : 0);
    uint8_t city_tile = (owner == 1) ? 5 : 6;

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == owner) {
            uint8_t mtn = count_adj_terrain(cities[i].x, cities[i].y, 3) * 3;
            uint8_t f_b = count_adj_terrain(cities[i].x, cities[i].y, 2) * 2;
            uint8_t l_b = cities[i].has_library ? lib_sci : 0;
            prod[owner] += 4 + f_b + masonry_bonus + civ_prod;
            science[owner] += 4 + mtn + l_b + civ_sci;
        }
    }
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == owner) {
            units[i].moves = 1;
            if (world[units[i].y][units[i].x] == city_tile && units[i].hp < units[i].max_hp) {
                units[i].hp++;
            }
        }
    }
}

uint8_t find_ai_city_site(uint8_t sx, uint8_t sy, uint8_t *out_x, uint8_t *out_y) {
    uint8_t x, y, c, best_dist = 255, found = 0;
    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) {
            uint8_t t = world[y][x];
            if (t != 1 && t != 2) continue;
            if (unit_at(x, y) != -1) continue;
            uint8_t too_close = 0;
            for (c = 0; c < MAX_CITIES; c++) {
                if (cities[c].active) {
                    uint8_t cd = iabs((int8_t)cities[c].x - (int8_t)x) +
                                 iabs((int8_t)cities[c].y - (int8_t)y);
                    if (cd < 4) { too_close = 1; break; }
                }
            }
            if (too_close) continue;
            uint8_t d = iabs((int8_t)sx - (int8_t)x) + iabs((int8_t)sy - (int8_t)y);
            if (d < best_dist) { best_dist = d; *out_x = x; *out_y = y; found = 1; }
        }
    }
    return found;
}

void ai_step_toward(uint8_t u_idx, uint8_t tx, uint8_t ty, uint8_t can_sail, uint8_t allow_attack, uint8_t ai_atk) {
    int8_t dx, dy;
    uint8_t ux = units[u_idx].x, uy = units[u_idx].y;
    uint16_t best_score = 0xFFFF;
    uint8_t best_x = ux, best_y = uy, found_step = 0;

    if (allow_attack) {
        for (dy = -1; dy <= 1; dy++) {
            for (dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                int8_t nx = (int8_t)ux + dx, ny = (int8_t)uy + dy;
                if (nx < 0 || nx >= cur_map_w || ny < 0 || ny >= cur_map_h) continue;
                if (world[ny][nx] == 4 && !can_sail) continue;
                int8_t target = unit_at((uint8_t)nx, (uint8_t)ny);
                if (target != -1 && units[target].owner == 1) {
                    uint8_t dmg = ai_atk;
                    uint8_t cdef = ((tech_unlocked[1] >= 3) ? 1 : 0) + ((civ_choice[1] == CIV_EGYPT) ? 1 : 0);
                    if (world[ny][nx] == 5 && cdef > 0) dmg = (dmg > cdef) ? (dmg - cdef) : 1;
                    if (units[target].hp <= dmg) units[target].active = 0;
                    else units[target].hp -= dmg;
                    return;
                }
                if (target == -1 && world[ny][nx] == 5) {
                    units[u_idx].x = (uint8_t)nx;
                    units[u_idx].y = (uint8_t)ny;
                    int8_t cap_c = city_at((uint8_t)nx, (uint8_t)ny);
                    if (cap_c != -1) { cities[cap_c].owner = 2; cities[cap_c].has_library = 0; }
                    world[ny][nx] = 6;
                    event_msg = 3;
                    if (count_cities(1) == 0) game_over = 2;
                    return;
                }
            }
        }
    }

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int8_t nx = (int8_t)ux + dx, ny = (int8_t)uy + dy;
            if (nx < 0 || nx >= cur_map_w || ny < 0 || ny >= cur_map_h) continue;
            uint8_t tile = world[ny][nx];
            if (tile == 4 && !can_sail) continue;
            if (unit_at((uint8_t)nx, (uint8_t)ny) != -1) continue;
            uint8_t adx = iabs((int8_t)tx - nx), ady = iabs((int8_t)ty - ny);
            uint8_t cheb = (adx > ady) ? adx : ady;
            uint16_t score = (uint16_t)cheb * 16 + (uint16_t)(adx + ady);
            if (score < best_score) { best_score = score; best_x = (uint8_t)nx; best_y = (uint8_t)ny; found_step = 1; }
        }
    }
    if (found_step) { units[u_idx].x = best_x; units[u_idx].y = best_y; }
}

void end_turn(void) {
    uint8_t i, c;
    selected_unit = -1;
    event_msg = 0;

    if (two_player_mode) {
        if (active_player == 1) {
            active_player = 2;
            collect_income(2);
            update_fog_of_war(2);
        } else {
            turn++;
            active_player = 1;
            collect_income(1);
            update_fog_of_war(1);
        }
        return;
    }

    turn++;
    collect_income(1);

    uint8_t ai_atk = (hard_mode ? 3 : 2) + ((civ_choice[2] == CIV_ROME || civ_choice[2] == CIV_VIKINGS) ? 1 : 0);
    uint8_t ai_can_sail = (civ_choice[2] == CIV_VIKINGS || turn >= 8);
    uint8_t ai_civ_prod = (civ_choice[2] == CIV_ROME) ? 1 : ((civ_choice[2] == CIV_EGYPT) ? 2 : 0);
    prod[2] += count_cities(2) * ((hard_mode ? 4 : 3) + ai_civ_prod);

    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active || units[i].owner != 2) continue;
        units[i].moves = 1;
        if (units[i].type == UNIT_SETTLER) {
            uint8_t gx = 0, gy = 0;
            if (find_ai_city_site(units[i].x, units[i].y, &gx, &gy)) {
                ai_step_toward(i, gx, gy, ai_can_sail, 0, 0);
                uint8_t t = world[units[i].y][units[i].x];
                if (t == 1 || t == 2) {
                    uint8_t too_close = 0;
                    for (c = 0; c < MAX_CITIES; c++) {
                        if (cities[c].active) {
                            uint8_t cd = iabs((int8_t)cities[c].x - (int8_t)units[i].x) +
                                         iabs((int8_t)cities[c].y - (int8_t)units[i].y);
                            if (cd < 4) { too_close = 1; break; }
                        }
                    }
                    if (!too_close && found_city(2, units[i].x, units[i].y)) {
                        uint8_t cx = units[i].x, cy = units[i].y;
                        units[i].active = 0;
                        if (fog[1][cy][cx] == FOG_VISIBLE) event_msg = 4;
                    }
                }
            }
        } else {
            uint8_t tx = 2, ty = 3, best_d = 255;
            for (c = 0; c < MAX_CITIES; c++) {
                if (cities[c].active && cities[c].owner == 1) {
                    uint8_t d = iabs((int8_t)cities[c].x - (int8_t)units[i].x) +
                                iabs((int8_t)cities[c].y - (int8_t)units[i].y);
                    if (d < best_d) { best_d = d; tx = cities[c].x; ty = cities[c].y; }
                }
            }
            ai_step_toward(i, tx, ty, ai_can_sail, 1, ai_atk);
        }
    }

    uint8_t dx, dy;
    uint8_t max_ai_c = 5 + map_size_idx;
    uint8_t ai_set_cost = (civ_choice[2] == CIV_EGYPT) ? 10 : 12;
    if (count_cities(2) < max_ai_c && count_units(2, UNIT_SETTLER) == 0 &&
        find_ai_city_site(cur_map_w - 4, cur_map_h / 2, &dx, &dy) && prod[2] >= ai_set_cost) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && unit_at(cities[c].x, cities[c].y) == -1) {
                prod[2] -= ai_set_cost;
                spawn_unit(2, UNIT_SETTLER, cities[c].x, cities[c].y);
                break;
            }
        }
    } else if (prod[2] >= 8) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && unit_at(cities[c].x, cities[c].y) == -1) {
                prod[2] -= 8;
                spawn_unit(2, UNIT_WARRIOR, cities[c].x, cities[c].y);
                break;
            }
        }
    }

    update_fog_of_war(1);
}

// =========================================================================
// PS2 GS RENDERING (640x448)
// =========================================================================
void get_terrain_pal(uint8_t t, uint8_t dim, uint32_t pal[4]) {
    if (t == 0) {
        pal[0] = rgba32(24, 38, 84, 128);
        pal[1] = rgba32(48, 72, 136, 128);
        pal[2] = rgba32(82, 112, 184, 128);
        pal[3] = rgba32(10, 16, 40, 128);
        return;
    }
    if (t == 1) { pal[0]=rgba32(128,200,80,128); pal[1]=rgba32(96,160,56,128); pal[2]=rgba32(192,240,112,128); pal[3]=rgba32(56,104,32,128); }
    else if (t == 2) { pal[0]=rgba32(104,176,72,128); pal[1]=rgba32(24,120,48,128); pal[2]=rgba32(72,200,88,128); pal[3]=rgba32(16,48,24,128); }
    else if (t == 3) { pal[0]=rgba32(112,168,80,128); pal[1]=rgba32(120,128,152,128); pal[2]=rgba32(248,248,248,128); pal[3]=rgba32(40,48,64,128); }
    else if (t == 4) { pal[0]=rgba32(16,80,192,128); pal[1]=rgba32(48,144,240,128); pal[2]=rgba32(144,232,248,128); pal[3]=rgba32(8,40,112,128); }
    else if (t == 5) { pal[0]=rgba32(128,200,80,128); pal[1]=rgba32(40,104,248,128); pal[2]=rgba32(248,208,32,128); pal[3]=rgba32(8,16,48,128); }
    else if (t == 6) { pal[0]=rgba32(128,200,80,128); pal[1]=rgba32(216,32,32,128); pal[2]=rgba32(248,136,40,128); pal[3]=rgba32(16,8,16,128); }
    else { pal[0]=rgba32(128,200,80,128); pal[1]=rgba32(200,152,56,128); pal[2]=rgba32(248,232,144,128); pal[3]=rgba32(56,40,16,128); }

    if (dim) {
        int i;
        for (i = 0; i < 4; i++) {
            uint8_t r = ((pal[i] & 0xFF) * 3) >> 2;
            uint8_t g = (((pal[i] >> 8) & 0xFF) * 3) >> 2;
            uint8_t b = (((pal[i] >> 16) & 0xFF) * 3) >> 2;
            pal[i] = rgba32(r, g, b, 128);
        }
    }
}

qword_t *render_frame_q(qword_t *q) {
    char buf[64];
    uint32_t white = rgba32(248, 248, 248, 128);
    uint32_t gold  = rgba32(248, 216, 64, 128);
    uint32_t cyan  = rgba32(96, 216, 248, 128);
    uint32_t bg    = rgba32(12, 18, 36, 128);
    uint32_t panel = rgba32(22, 32, 60, 128);

    q = draw_rect_q(q, 0, 0, 640, 448, bg);

    if (ui_mode == 3) {
        q = draw_text_q(q, 140, 40, "====================", 2, gold);
        q = draw_text_q(q, 140, 64, "*    POCKET CIV    *", 2, white);
        q = draw_text_q(q, 140, 88, "====================", 2, gold);

        int y = 140;
        if (has_save_file) {
            q = draw_text_q(q, 160, y, (menu_idx == 0) ? "> CONTINUE GAME" : "  CONTINUE GAME", 2, white);
            sprintf(buf, "(%s %UX%U T%u)", civ_names[saved_civ_preview],
                    map_dims[saved_size_preview], map_dims[saved_size_preview], saved_turn_preview);
            q = draw_text_q(q, 176, y + 20, buf, 2, cyan);
            y += 52;
        }
        uint8_t opt_base = has_save_file ? 1 : 0;
        q = draw_text_q(q, 160, y,      (menu_idx == opt_base)     ? "> 1P CAMPAIGN"      : "  1P CAMPAIGN",      2, white);
        q = draw_text_q(q, 160, y + 36, (menu_idx == opt_base + 1) ? "> 2P VERSUS BATTLE" : "  2P VERSUS BATTLE", 2, white);
        q = draw_text_q(q, 160, y + 72, (menu_idx == opt_base + 2) ? "> HOW TO PLAY"      : "  HOW TO PLAY",      2, white);

        q = draw_text_q(q, 120, 396, "PS2 EDITION - NETHERSX2 ISO", 2, cyan);
        return q;
    }

    if (ui_mode == 5) {
        uint8_t c;
        sprintf(buf, "=== P%u SELECT CIVILIZATION ===", active_player);
        q = draw_text_q(q, 80, 24, buf, 2, gold);
        for (c = 0; c < NUM_CIVS; c++) {
            int y = 68 + c * 68;
            sprintf(buf, "%c%s", (menu_idx == c) ? '>' : ' ', civ_titles[c]);
            q = draw_text_q(q, 60, y, buf, 2, (menu_idx == c) ? gold : white);
            q = draw_text_q(q, 92, y + 22, civ_bonus1[c], 2, cyan);
        }
        sprintf(buf, "BONUS 2: %s", civ_bonus2[menu_idx]);
        q = draw_text_q(q, 60, 356, buf, 2, gold);
        q = draw_text_q(q, 60, 404, "X: CONFIRM        O: BACK", 2, white);
        return q;
    }

    if (ui_mode == 6) {
        q = draw_text_q(q, 120, 28, "===== WORLD SETUP =====", 2, gold);
        sprintf(buf, "P1 CIV: %s   %s", civ_names[civ_choice[1]],
                two_player_mode ? civ_names[civ_choice[2]] : "VS AI");
        q = draw_text_q(q, 80, 72, buf, 2, cyan);

        sprintf(buf, "%cMAP SIZE: %s", (menu_idx == 0) ? '>' : ' ', map_size_names[map_size_idx]);
        q = draw_text_q(q, 80, 132, buf, 2, (menu_idx == 0) ? gold : white);

        sprintf(buf, "%cDIFFICULTY: %s", (menu_idx == 1) ? '>' : ' ', hard_mode ? "HARD" : "NORMAL");
        q = draw_text_q(q, 80, 192, buf, 2, (menu_idx == 1) ? gold : white);

        q = draw_text_q(q, 80, 268, (menu_idx == 2) ? "> LAUNCH CAMPAIGN!" : "  LAUNCH CAMPAIGN!", 2,
                        (menu_idx == 2) ? gold : white);
        q = draw_text_q(q, 80, 404, "X: SELECT/CHANGE   O: BACK", 2, white);
        return q;
    }

    if (ui_mode == 4) {
        q = draw_text_q(q, 110, 28, "====== HOW TO PLAY ======", 2, gold);
        q = draw_text_q(q, 64, 80,  "D-PAD: MOVE CURSOR", 2, white);
        q = draw_text_q(q, 64, 112, "CROSS (X): SELECT / MOVE / ATTACK", 2, white);
        q = draw_text_q(q, 64, 144, "CIRCLE (O): FOUND CITY / BUILD MENU", 2, white);
        q = draw_text_q(q, 64, 176, "TRIANGLE: TECH TREE   SQUARE: END TURN", 2, white);
        q = draw_text_q(q, 64, 208, "START: SYSTEM MENU & MEMORY CARD SAVE", 2, white);
        q = draw_text_q(q, 64, 264, "VICTORY: CAPTURE ALL ENEMY CITIES", 2, cyan);
        q = draw_text_q(q, 64, 296, "         OR RESEARCH TECH 6 (80 SCI)", 2, cyan);
        q = draw_text_q(q, 64, 404, "PRESS X OR O TO RETURN", 2, gold);
        return q;
    }

    if (ui_mode == 7) {
        q = draw_text_q(q, 120, 32, "===== SYSTEM MENU =====", 2, gold);
        sprintf(buf, "P%u %s  TURN %u (%UX%U)", active_player, civ_names[civ_choice[active_player]],
                turn, cur_map_w, cur_map_h);
        q = draw_text_q(q, 80, 80, buf, 2, cyan);

        q = draw_text_q(q, 120, 140, (menu_idx == 0) ? "> RESUME GAME" : "  RESUME GAME", 2, white);
        if (!two_player_mode) {
            q = draw_text_q(q, 120, 184, (menu_idx == 1) ? "> SAVE TO MEMORY CARD" : "  SAVE TO MEMORY CARD", 2, white);
            q = draw_text_q(q, 120, 228, (menu_idx == 2) ? "> SAVE & QUIT TO TITLE" : "  SAVE & QUIT TO TITLE", 2, white);
        } else {
            q = draw_text_q(q, 120, 184, (menu_idx == 1) ? "> QUIT TO TITLE" : "  QUIT TO TITLE", 2, white);
        }
        q = draw_text_q(q, 120, 404, "X: SELECT          O: BACK", 2, white);
        return q;
    }

    if (ui_mode == 1) {
        uint8_t my_tech = tech_unlocked[active_player];
        sprintf(buf, "P%u %s TECH TREE", active_player, civ_names[civ_choice[active_player]]);
        q = draw_text_q(q, 60, 24, buf, 2, gold);
        sprintf(buf, "SCIENCE: %u   TIER: %u/6", science[active_player], my_tech);
        q = draw_text_q(q, 60, 52, buf, 2, cyan);

        uint8_t row_idx;
        for (row_idx = 0; row_idx < 4; row_idx++) {
            uint8_t t = tech_scroll + row_idx;
            if (t >= NUM_TECHS) break;
            int y = 96 + row_idx * 68;
            sprintf(buf, "%c%s %s", (menu_idx == t) ? '>' : ' ',
                    tech_names[t], (my_tech > t) ? "[DONE]" : "");
            q = draw_text_q(q, 48, y, buf, 2, (menu_idx == t) ? gold : white);
            q = draw_text_q(q, 80, y + 22, tech_descs[t], 2, cyan);
        }
        q = draw_text_q(q, 60, 404, "X: RESEARCH        O: BACK TO MAP", 2, white);
        return q;
    }

    if (ui_mode == 2) {
        uint8_t cx = cur_x[active_player], cy = cur_y[active_player];
        int8_t c_idx = city_at(cx, cy);
        uint8_t has_lib = (c_idx != -1) ? cities[c_idx].has_library : 0;
        uint8_t my_tech = tech_unlocked[active_player];
        uint8_t ociv = civ_choice[active_player];
        uint8_t lib_sci = ((my_tech >= 5) ? 6 : 4) + ((ociv == CIV_GREECE) ? 2 : 0);
        uint8_t set_cost = (ociv == CIV_EGYPT) ? 8 : 10;
        uint8_t w_hp = 3 + ((my_tech >= 4) ? 1 : 0) + ((ociv == CIV_ROME) ? 1 : 0);
        uint8_t w_atk = 2 + ((my_tech >= 4) ? 1 : 0) + ((ociv == CIV_ROME) ? 1 : 0) + ((ociv == CIV_VIKINGS) ? 1 : 0);
        uint8_t cat_atk = 4 + ((my_tech >= 4) ? 1 : 0) + ((ociv == CIV_VIKINGS) ? 1 : 0);

        sprintf(buf, "P%u %s CITY (PROD: %u)", active_player, civ_names[ociv], prod[active_player]);
        q = draw_text_q(q, 60, 24, buf, 2, gold);

        sprintf(buf, "%c1. WARRIOR (6P) HP:%u ATK:%u", (menu_idx == 0) ? '>' : ' ', w_hp, w_atk);
        q = draw_text_q(q, 48, 76, buf, 2, (menu_idx == 0) ? gold : white);

        sprintf(buf, "%c2. ARCHER  (8P) %s", (menu_idx == 1) ? '>' : ' ', (my_tech >= 1) ? "RNG:2" : "[ARCHERY]");
        q = draw_text_q(q, 48, 132, buf, 2, (menu_idx == 1) ? gold : white);

        sprintf(buf, "%c3. SETTLER (%uP) NEW CITY", (menu_idx == 2) ? '>' : ' ', set_cost);
        q = draw_text_q(q, 48, 188, buf, 2, (menu_idx == 2) ? gold : white);

        sprintf(buf, "%c4. LIBRARY (8P) +%u SCI %s", (menu_idx == 3) ? '>' : ' ', lib_sci, has_lib ? "[OK]" : "");
        q = draw_text_q(q, 48, 244, buf, 2, (menu_idx == 3) ? gold : white);

        if (my_tech >= 5) sprintf(buf, "%c5. CATAPULT(12P) SIEGE ATK:%u", (menu_idx == 4) ? '>' : ' ', cat_atk);
        else sprintf(buf, "%c5. CATAPULT(12P) [MATH TECH]", (menu_idx == 4) ? '>' : ' ');
        q = draw_text_q(q, 48, 300, buf, 2, (menu_idx == 4) ? gold : white);

        q = draw_text_q(q, 60, 404, "X: BUILD           O: BACK TO MAP", 2, white);
        return q;
    }

    // ui_mode == 0: Map + Top HUD Bar
    uint8_t cx = cur_x[active_player], cy = cur_y[active_player];
    if (cx < 9) cam_x = 0;
    else if (cx > cur_map_w - 10) cam_x = (cur_map_w > VIEW_W) ? (cur_map_w - VIEW_W) : 0;
    else cam_x = cx - 9;

    if (cy < 6) cam_y = 0;
    else if (cy > cur_map_h - 6) cam_y = (cur_map_h > VIEW_H) ? (cur_map_h - VIEW_H) : 0;
    else cam_y = cy - 6;

    int vx, vy;
    uint32_t tpal[4];
    for (vy = 0; vy < VIEW_H; vy++) {
        for (vx = 0; vx < VIEW_W; vx++) {
            uint8_t mx = cam_x + vx;
            uint8_t my = cam_y + vy;
            int sx = 16 + vx * TILE_PX;
            int sy = 52 + vy * TILE_PX;
            if (mx >= cur_map_w || my >= cur_map_h) continue;

            uint8_t f = fog[active_player][my][mx];
            if (f == FOG_UNEXPLORED) {
                get_terrain_pal(0, 0, tpal);
                q = draw_art16_q(q, sx, sy, terrain_art[0], tpal, 1);
            } else {
                uint8_t t = world[my][mx];
                get_terrain_pal(t, (f == FOG_EXPLORED), tpal);
                q = draw_art16_q(q, sx, sy, terrain_art[t], tpal, 1);
            }
        }
    }

    // Units
    uint32_t p1_pal[4] = { 0, rgba32(48, 128, 248, 128), rgba32(248, 248, 248, 128), rgba32(8, 8, 16, 128) };
    uint32_t p2_pal[4] = { 0, rgba32(240, 40, 40, 128), rgba32(248, 192, 48, 128), rgba32(8, 8, 16, 128) };
    uint8_t i;
    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) continue;
        if (units[i].owner != active_player && fog[active_player][units[i].y][units[i].x] != FOG_VISIBLE) continue;
        if (units[i].x < cam_x || units[i].x >= cam_x + VIEW_W) continue;
        if (units[i].y < cam_y || units[i].y >= cam_y + VIEW_H) continue;

        int sx = 16 + (units[i].x - cam_x) * TILE_PX;
        int sy = 52 + (units[i].y - cam_y) * TILE_PX;
        uint8_t art_idx = (units[i].owner == 1) ? units[i].type
                        : ((units[i].type == UNIT_SETTLER) ? 1 : ((units[i].type == UNIT_CATAPULT) ? 4 : 5));
        q = draw_art16_q(q, sx, sy, sprite_art[art_idx], (units[i].owner == 1) ? p1_pal : p2_pal, 0);
    }

    // Blinking Cursor
    if ((anim_timer & 16) == 0) {
        uint32_t cur_pal[4] = { 0, rgba32(224, 144, 0, 128), rgba32(248, 240, 48, 128), rgba32(8, 8, 8, 128) };
        int sx = 16 + (cx - cam_x) * TILE_PX;
        int sy = 52 + (cy - cam_y) * TILE_PX;
        q = draw_art16_q(q, sx, sy, sprite_art[0], cur_pal, 0);
    }

    // Top HUD Panel
    q = draw_rect_q(q, 0, 0, 640, 46, panel);
    uint8_t enemy_id = (active_player == 1) ? 2 : 1;
    sprintf(buf, "P%u(%s) T%u PROD:%u SCI:%u FOE:%u (%u,%u)",
            active_player, civ_names[civ_choice[active_player]], turn,
            prod[active_player], science[active_player], count_cities(enemy_id), cx, cy);
    q = draw_text_q(q, 16, 6, buf, 2, gold);

    const char *msg = "X:SEL  O:CITY/BUILD  TRI:TECH  SQ:END TURN";
    if (game_over == 1) msg = "DOMINATION VICTORY! PRESS START FOR MENU";
    else if (game_over == 3) msg = "SCIENCE VICTORY! PRESS START FOR MENU";
    else if (game_over == 2) msg = "DEFEAT! PRESS START FOR MENU";
    else if (event_msg == 1) msg = "RUINS EXPLORED! +10 SCIENCE +5 PROD!";
    else if (event_msg == 2) msg = "NEW CITY FOUNDED!";
    else if (event_msg == 3) msg = "ENEMY CITADEL CAPTURED!";
    else if (event_msg == 4) msg = "ENEMY FOUNDED A NEW CITADEL!";
    else if (event_msg == 6) msg = "CAMPAIGN LOADED FROM MEMORY CARD!";
    else if (event_msg == 7) msg = "GAME SAVED TO MEMORY CARD!";
    else if (selected_unit != -1) msg = "UNIT SELECTED: X=MOVE/ATK  O=FOUND/CANCEL";
    q = draw_text_q(q, 16, 26, msg, 2, white);

    return q;
}

// =========================================================================
// MAIN LOOP
// =========================================================================
int main(void) {
    SifInitRpc(0);
    SifLoadFileInit();
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);

    padInit(0);
    padPortOpen(0, 0, padBuf[0]);
    padPortOpen(1, 0, padBuf[1]);
    mcInit(MC_TYPE_MC);

    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);

    fb[0].width = 640; fb[0].height = 448; fb[0].mask = 0; fb[0].psm = GS_PSM_32;
    fb[0].address = graph_vram_allocate(640, 448, GS_PSM_32, GRAPH_ALIGN_PAGE);
    fb[1].width = 640; fb[1].height = 448; fb[1].mask = 0; fb[1].psm = GS_PSM_32;
    fb[1].address = graph_vram_allocate(640, 448, GS_PSM_32, GRAPH_ALIGN_PAGE);
    zb.enable = 0; zb.mask = 1; zb.method = 0; zb.zsm = GS_PSMZ_16; zb.address = 0;

    graph_initialize(fb[0].address, 640, 448, GS_PSM_32, 0, 0);

    pkt_buf[0] = packet_init(8192, PACKET_NORMAL);
    pkt_buf[1] = packet_init(8192, PACKET_NORMAL);

    check_save_exists();
    struct padButtonStatus buttons;

    while (1) {
        anim_timer++;
        rng_state = (rng_state << 1) ^ (rng_state >> 31) ^ (uint32_t)anim_timer;

        int port = (two_player_mode && active_player == 2) ? 1 : 0;
        if (padGetState(port, 0) != PAD_STATE_STABLE) port = 0; // Fallback to Port 1 pass-and-play!

        uint32_t pressed = 0;
        if (padRead(port, 0, &buttons) != 0) {
            uint32_t paddata = 0xFFFF ^ buttons.btns;
            pressed = paddata & ~old_pad[port];
            old_pad[port] = paddata;
        }

        if (pressed) {
            if (ui_mode == 3) {
                uint8_t max_opt = has_save_file ? 3 : 2;
                if ((pressed & PAD_UP) && menu_idx > 0) menu_idx--;
                else if ((pressed & PAD_DOWN) && menu_idx < max_opt) menu_idx++;
                else if (pressed & (PAD_CROSS | PAD_START)) {
                    uint8_t opt = has_save_file ? menu_idx : (menu_idx + 1);
                    if (opt == 0) load_game_from_mc();
                    else if (opt == 1) { two_player_mode = 0; active_player = 1; ui_mode = 5; menu_idx = civ_choice[1]; }
                    else if (opt == 2) { two_player_mode = 1; active_player = 1; ui_mode = 5; menu_idx = civ_choice[1]; }
                    else { ui_mode = 4; }
                }
            } else if (ui_mode == 5) {
                if ((pressed & PAD_UP) && menu_idx > 0) menu_idx--;
                else if ((pressed & PAD_DOWN) && menu_idx < NUM_CIVS - 1) menu_idx++;
                else if (pressed & (PAD_CROSS | PAD_START)) {
                    civ_choice[active_player] = menu_idx;
                    if (two_player_mode && active_player == 1) {
                        active_player = 2;
                        menu_idx = civ_choice[2];
                    } else {
                        active_player = 1;
                        ui_mode = 6;
                        menu_idx = 0;
                    }
                } else if (pressed & PAD_CIRCLE) {
                    ui_mode = 3; menu_idx = 0;
                }
            } else if (ui_mode == 6) {
                if ((pressed & PAD_UP) && menu_idx > 0) menu_idx--;
                else if ((pressed & PAD_DOWN) && menu_idx < 2) menu_idx++;
                else if (pressed & (PAD_LEFT | PAD_RIGHT | PAD_CROSS | PAD_START)) {
                    if (menu_idx == 0) map_size_idx = (map_size_idx + 1) % 3;
                    else if (menu_idx == 1) hard_mode = !hard_mode;
                    else if (menu_idx == 2 && (pressed & (PAD_CROSS | PAD_START))) start_new_game(two_player_mode);
                } else if (pressed & PAD_CIRCLE) {
                    ui_mode = 5; menu_idx = civ_choice[1];
                }
            } else if (ui_mode == 4) {
                if (pressed & (PAD_CROSS | PAD_CIRCLE | PAD_START)) { ui_mode = 3; menu_idx = 0; }
            } else if (ui_mode == 7) {
                uint8_t max_p = two_player_mode ? 1 : 2;
                if ((pressed & PAD_UP) && menu_idx > 0) menu_idx--;
                else if ((pressed & PAD_DOWN) && menu_idx < max_p) menu_idx++;
                else if (pressed & (PAD_CROSS | PAD_START)) {
                    if (menu_idx == 0) ui_mode = 0;
                    else if (!two_player_mode && menu_idx == 1) { save_game_to_mc(); event_msg = 7; ui_mode = 0; }
                    else { if (!two_player_mode) save_game_to_mc(); ui_mode = 3; menu_idx = 0; }
                } else if (pressed & PAD_CIRCLE) {
                    ui_mode = 0;
                }
            } else if (game_over) {
                if (pressed & (PAD_START | PAD_CROSS)) { check_save_exists(); ui_mode = 3; menu_idx = 0; }
            } else if (ui_mode == 0) {
                uint8_t *cx = &cur_x[active_player];
                uint8_t *cy = &cur_y[active_player];
                uint8_t enemy_id = (active_player == 1) ? 2 : 1;
                uint8_t my_city_tile = (active_player == 1) ? 5 : 6;
                uint8_t foe_city_tile = (active_player == 1) ? 6 : 5;

                if (pressed & PAD_LEFT)  { event_msg = 0; if (*cx > 0) (*cx)--; }
                if (pressed & PAD_RIGHT) { event_msg = 0; if (*cx < cur_map_w - 1) (*cx)++; }
                if (pressed & PAD_UP)    { event_msg = 0; if (*cy > 0) (*cy)--; }
                if (pressed & PAD_DOWN)  { event_msg = 0; if (*cy < cur_map_h - 1) (*cy)++; }

                if (pressed & PAD_START) { ui_mode = 7; menu_idx = 0; }
                else if (pressed & PAD_TRIANGLE) { ui_mode = 1; menu_idx = 0; tech_scroll = 0; }
                else if (pressed & PAD_SQUARE) { end_turn(); }
                else if (pressed & PAD_CROSS) {
                    int8_t target_u = unit_at(*cx, *cy);
                    if (selected_unit == -1) {
                        if (target_u != -1 && units[target_u].owner == active_player && units[target_u].moves > 0) {
                            selected_unit = target_u;
                        }
                    } else {
                        Unit *u = &units[selected_unit];
                        uint8_t dx = iabs((int8_t)*cx - (int8_t)u->x);
                        uint8_t dy = iabs((int8_t)*cy - (int8_t)u->y);
                        uint8_t mdist = (dx > dy) ? dx : dy;
                        uint8_t ociv = civ_choice[active_player];
                        uint8_t otech = tech_unlocked[active_player];
                        uint8_t atk = (u->type == UNIT_CATAPULT) ? 4 : 2;
                        if (otech >= 4) atk++;
                        if (u->type == UNIT_WARRIOR && ociv == CIV_ROME) atk++;
                        if (ociv == CIV_VIKINGS && u->type > UNIT_SETTLER) atk++;
                        if (u->type == UNIT_CATAPULT && world[*cy][*cx] == foe_city_tile) atk++;

                        if ((u->type == UNIT_ARCHER || u->type == UNIT_CATAPULT) &&
                            mdist >= 1 && mdist <= 2 && target_u != -1 && units[target_u].owner == enemy_id &&
                            fog[active_player][*cy][*cx] == FOG_VISIBLE) {
                            if (units[target_u].hp <= atk) units[target_u].active = 0;
                            else units[target_u].hp -= atk;
                            u->moves = 0;
                        } else if (mdist == 1 && (world[*cy][*cx] != 4 || otech >= 2)) {
                            if (target_u != -1 && units[target_u].owner == enemy_id) {
                                if (units[target_u].hp <= atk) {
                                    units[target_u].active = 0;
                                    u->x = *cx; u->y = *cy;
                                    if (world[*cy][*cx] == 7) { world[*cy][*cx] = 1; science[active_player] += 10; prod[active_player] += 5; event_msg = 1; }
                                } else {
                                    units[target_u].hp -= atk;
                                    if (u->hp > 1) u->hp -= 1;
                                }
                                u->moves = 0;
                            } else if (target_u == -1) {
                                u->x = *cx; u->y = *cy; u->moves = 0;
                                if (world[*cy][*cx] == 7) { world[*cy][*cx] = 1; science[active_player] += 10; prod[active_player] += 5; event_msg = 1; }
                                if (world[*cy][*cx] == foe_city_tile) {
                                    int8_t cap_c = city_at(*cx, *cy);
                                    if (cap_c != -1) { cities[cap_c].owner = active_player; cities[cap_c].has_library = 0; }
                                    world[*cy][*cx] = my_city_tile;
                                    event_msg = 3;
                                    if (count_cities(enemy_id) == 0) game_over = 1;
                                }
                            }
                        }
                        selected_unit = -1;
                        update_fog_of_war(active_player);
                    }
                } else if (pressed & PAD_CIRCLE) {
                    int8_t hover_u = unit_at(*cx, *cy);
                    int8_t s_idx = (selected_unit != -1 && units[selected_unit].type == UNIT_SETTLER) ? selected_unit
                                 : ((hover_u != -1 && units[hover_u].owner == active_player && units[hover_u].type == UNIT_SETTLER) ? hover_u : -1);
                    if (s_idx != -1) {
                        if (found_city(active_player, units[s_idx].x, units[s_idx].y)) {
                            units[s_idx].active = 0;
                            selected_unit = -1;
                            event_msg = 2;
                            update_fog_of_war(active_player);
                        }
                    } else if (world[*cy][*cx] == my_city_tile) {
                        selected_unit = -1; ui_mode = 2; menu_idx = 0;
                    } else {
                        selected_unit = -1;
                    }
                }
            } else if (ui_mode == 1) {
                uint8_t my_tech = tech_unlocked[active_player];
                if ((pressed & PAD_UP) && menu_idx > 0) { menu_idx--; if (menu_idx < tech_scroll) tech_scroll = menu_idx; }
                if ((pressed & PAD_DOWN) && menu_idx < NUM_TECHS - 1) { menu_idx++; if (menu_idx >= tech_scroll + 4) tech_scroll = menu_idx - 3; }
                if ((pressed & PAD_CROSS) && menu_idx == my_tech && science[active_player] >= tech_costs[menu_idx]) {
                    science[active_player] -= tech_costs[menu_idx];
                    tech_unlocked[active_player]++;
                    if (tech_unlocked[active_player] == 4) {
                        uint8_t i;
                        for (i = 0; i < MAX_UNITS; i++) {
                            if (units[i].active && units[i].owner == active_player && units[i].type > UNIT_SETTLER) {
                                units[i].max_hp++; units[i].hp++;
                            }
                        }
                    }
                    if (tech_unlocked[active_player] == NUM_TECHS) { game_over = 3; ui_mode = 0; }
                }
                if (pressed & PAD_CIRCLE) ui_mode = 0;
            } else if (ui_mode == 2) {
                uint8_t cx = cur_x[active_player], cy = cur_y[active_player];
                int8_t c_idx = city_at(cx, cy);
                uint8_t my_tech = tech_unlocked[active_player];
                uint8_t set_cost = (civ_choice[active_player] == CIV_EGYPT) ? 8 : 10;
                if (pressed & PAD_UP) menu_idx = (menu_idx > 0) ? (menu_idx - 1) : 4;
                if (pressed & PAD_DOWN) menu_idx = (menu_idx + 1) % 5;
                if (pressed & PAD_CROSS) {
                    if (menu_idx == 0 && prod[active_player] >= 6 && unit_at(cx, cy) == -1) { prod[active_player] -= 6; spawn_unit(active_player, UNIT_WARRIOR, cx, cy); ui_mode = 0; }
                    else if (menu_idx == 1 && my_tech >= 1 && prod[active_player] >= 8 && unit_at(cx, cy) == -1) { prod[active_player] -= 8; spawn_unit(active_player, UNIT_ARCHER, cx, cy); ui_mode = 0; }
                    else if (menu_idx == 2 && prod[active_player] >= set_cost && unit_at(cx, cy) == -1) { prod[active_player] -= set_cost; spawn_unit(active_player, UNIT_SETTLER, cx, cy); ui_mode = 0; }
                    else if (menu_idx == 3 && prod[active_player] >= 8 && c_idx != -1 && !cities[c_idx].has_library) { prod[active_player] -= 8; cities[c_idx].has_library = 1; ui_mode = 0; }
                    else if (menu_idx == 4 && my_tech >= 5 && prod[active_player] >= 12 && unit_at(cx, cy) == -1) { prod[active_player] -= 12; spawn_unit(active_player, UNIT_CATAPULT, cx, cy); ui_mode = 0; }
                }
                if (pressed & PAD_CIRCLE) ui_mode = 0;
            }
        }

        // Render Frame to Backbuffer & Flip on VSync
        packet_t *current = pkt_buf[ctx];
        qword_t *q = current->data;

        q = draw_setup_environment(q, 0, &fb[ctx], &zb);
        q = draw_primitive_xyoffset(q, 0, 2048 - 320, 2048 - 224);
        q = render_frame_q(q);
        q = draw_finish(q);

        dma_wait_fast();
        dma_channel_send_normal(DMA_CHANNEL_GIF, current->data, q - current->data, 0, 0);
        draw_wait_finish();

        graph_wait_vsync();
        graph_set_framebuffer_filtered(fb[ctx].address, 640, GS_PSM_32, 0, 0);
        ctx ^= 1;
    }
    return 0;
}
