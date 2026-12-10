#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <psxgpu.h>
#include <psxpad.h>
#include <psxapi.h>
#include <psxetc.h>

#define OT_LEN 8
#define SCREEN_W 320
#define SCREEN_H 240

DISPENV disp[2];
DRAWENV draw[2];
int db = 0;

u_long ot[2][OT_LEN];
char pribuff[2][65536];
char *nextpri;

u_char padbuff[2][34];
u_short pad_curr = 0, pad_prev = 0, pad_trig = 0;

// Назначаемые кнопки (по умолчанию хват боком направо)
u_short key_shoot  = PAD_CROSS;
u_short key_aim    = PAD_R2;
u_short key_reload = PAD_SQUARE;
u_short key_up     = PAD_LEFT;
u_short key_down   = PAD_RIGHT;
u_short key_left   = PAD_DOWN;
u_short key_right  = PAD_UP;

enum {
    ST_TITLE,
    ST_DIFFICULTY,
    ST_WEAPON,
    ST_CONTROLS,
    ST_TUTORIAL,
    ST_GAME,
    ST_WIN
};
int state = ST_TITLE;
int prev_state = ST_TITLE;

int difficulty = 0;
int weapon = 0;
int menu_idx = 0;

int remap_active = 0;
int remap_timer = 0;
int remap_slot = 0;

int cx = 160, cy = 120;
int tx = 160, ty = 100;
int target_timer = 0;
int hits = 0;
int ammo = 5;
int max_ammo = 5;
int recoil_y = 0;
int recoil_gun = 0;
int breath_tick = 0;
int reload_timer = 0;
int frame_cnt = 0;

void draw_rect(int x, int y, int w, int h, u_char r, u_char g, u_char b) {
    TILE *tile = (TILE*)nextpri;
    setTile(tile);
    setXY0(tile, x, y);
    setWH(tile, w, h);
    setRGB0(tile, r, g, b);
    addPrim(ot[db], tile);
    nextpri += sizeof(TILE);
}

// Встроенный пиксельный шрифт 5x7 для русского языка и цифр
const u_char font5x7[][5] = {
    {0x7E,0x11,0x11,0x11,0x7E}, // А (0)
    {0x7F,0x49,0x49,0x49,0x31}, // Б (1)
    {0x7F,0x49,0x49,0x49,0x36}, // В (2)
    {0x7F,0x01,0x01,0x01,0x03}, // Г (3)
    {0x60,0x3E,0x21,0x3F,0x60}, // Д (4)
    {0x7F,0x49,0x49,0x49,0x41}, // Е (5)
    {0x77,0x08,0x7F,0x08,0x77}, // Ж (6)
    {0x22,0x41,0x49,0x49,0x36}, // З (7)
    {0x7F,0x10,0x08,0x04,0x7F}, // И (8)
    {0x7F,0x10,0x09,0x04,0x7F}, // Й (9)
    {0x7F,0x08,0x14,0x22,0x41}, // К (10)
    {0x40,0x3E,0x01,0x01,0x7F}, // Л (11)
    {0x7F,0x02,0x0C,0x02,0x7F}, // М (12)
    {0x7F,0x08,0x08,0x08,0x7F}, // Н (13)
    {0x3E,0x41,0x41,0x41,0x3E}, // О (14)
    {0x7F,0x01,0x01,0x01,0x7F}, // П (15)
    {0x7F,0x09,0x09,0x09,0x06}, // Р (16)
    {0x3E,0x41,0x41,0x41,0x22}, // С (17)
    {0x01,0x01,0x7F,0x01,0x01}, // Т (18)
    {0x27,0x48,0x48,0x48,0x3F}, // У (19)
    {0x1C,0x22,0x7F,0x22,0x1C}, // Ф (20)
    {0x63,0x14,0x08,0x14,0x63}, // Х (21)
    {0x3F,0x20,0x20,0x3F,0x60}, // Ц (22)
    {0x07,0x08,0x08,0x08,0x7F}, // Ч (23)
    {0x7F,0x40,0x7E,0x40,0x7F}, // Ш (24)
    {0x3F,0x20,0x3F,0x20,0x7F}, // Щ (25)
    {0x7F,0x48,0x48,0x30,0x00}, // Ь (26)
    {0x7F,0x48,0x30,0x00,0x7F}, // Ы (27)
    {0x22,0x41,0x49,0x49,0x3E}, // Э (28)
    {0x7F,0x08,0x3E,0x41,0x3E}, // Ю (29)
    {0x46,0x29,0x19,0x09,0x7F}, // Я (30)
    {0x3E,0x51,0x49,0x45,0x3E}, // 0 (31)
    {0x00,0x42,0x7F,0x40,0x00}, // 1 (32)
    {0x42,0x61,0x51,0x49,0x46}, // 2 (33)
    {0x21,0x41,0x45,0x4B,0x31}, // 3 (34)
    {0x18,0x14,0x12,0x7F,0x10}, // 4 (35)
    {0x27,0x45,0x45,0x45,0x39}, // 5 (36)
    {0x3C,0x4A,0x49,0x49,0x30}, // 6 (37)
    {0x01,0x71,0x09,0x05,0x03}, // 7 (38)
    {0x36,0x49,0x49,0x49,0x36}, // 8 (39)
    {0x06,0x49,0x49,0x29,0x1E}, // 9 (40)
    {0x00,0x36,0x36,0x00,0x00}, // : (41)
    {0x08,0x08,0x08,0x08,0x08}, // - (42)
    {0x20,0x10,0x08,0x04,0x02}, // / (43)
    {0x00,0x00,0x5F,0x00,0x00}, // ! (44)
    {0x00,0x60,0x60,0x00,0x00}, // . (45)
    {0x14,0x22,0x41,0x00,0x00}, // > (46)
    {0x00,0x3E,0x41,0x00,0x00}, // ( (47)
    {0x00,0x41,0x3E,0x00,0x00}, // ) (48)
    {0x08,0x1C,0x3E,0x1C,0x08}, // ^ (49)
    {0x00,0x00,0x00,0x00,0x00}  // Пробел (50)
};

int get_rus_idx(const char *s, int *step) {
    u_char c1 = (u_char)s[0];
    u_char c2 = (u_char)s[1];
    *step = 1;
    if (c1 == 0xD0) {
        *step = 2;
        if (c2 >= 0x90 && c2 <= 0x95) return c2 - 0x90;      // А-Е
        if (c2 == 0x81) return 5;                            // Ё -> Е
        if (c2 >= 0x96 && c2 <= 0xAF) return c2 - 0x90 + 1;  // Ж-Я
        if (c2 >= 0xB0 && c2 <= 0xB5) return c2 - 0xB0;      // а-е
        if (c2 >= 0xB6 && c2 <= 0xBF) return c2 - 0xB0 + 1;  // ж-п
    } else if (c1 == 0xD1) {
        *step = 2;
        if (c2 == 0x91) return 5;                            // ё -> Е
        if (c2 >= 0x80 && c2 <= 0x8F) return c2 - 0x80 + 17; // р-я
    }
    if (c1 >= '0' && c1 <= '9') return 31 + (c1 - '0');
    if (c1 == ':') return 41;
    if (c1 == '-') return 42;
    if (c1 == '/') return 43;
    if (c1 == '!') return 44;
    if (c1 == '.') return 45;
    if (c1 == '>') return 46;
    if (c1 == '(') return 47;
    if (c1 == ')') return 48;
    if (c1 == '^') return 49;
    return 50;
}

void draw_text(int x, int y, const char *str, u_char r, u_char g, u_char b) {
    int cur_x = x;
    while (*str) {
        int step = 1;
        int idx = get_rus_idx(str, &step);
        if (idx < 50) {
            for (int col = 0; col < 5; col++) {
                u_char line = font5x7[idx][col];
                for (int row = 0; row < 7; row++) {
                    if (line & (1 << row)) {
                        draw_rect(cur_x + col, y + row, 1, 1, r, g, b);
                    }
                }
            }
        }
        cur_x += 6;
        str += step;
    }
}

void init_system(void) {
    ResetGraph(0);
    SetDefDispEnv(&disp[0], 0, 0, SCREEN_W, SCREEN_H);
    SetDefDispEnv(&disp[1], 0, SCREEN_H, SCREEN_W, SCREEN_H);
    SetDefDrawEnv(&draw[0], 0, SCREEN_H, SCREEN_W, SCREEN_H);
    SetDefDrawEnv(&draw[1], 0, 0, SCREEN_W, SCREEN_H);

    setRGB0(&draw[0], 25, 30, 45);
    setRGB0(&draw[1], 25, 30, 45);
    draw[0].isbg = 1;
    draw[1].isbg = 1;

    PutDispEnv(&disp[0]);
    PutDrawEnv(&draw[0]);

    InitPAD(padbuff[0], 34, padbuff[1], 34);
    StartPAD();
    ChangeClearPAD(1);
}

void read_pad(void) {
    PADTYPE *pad = (PADTYPE*)padbuff[0];
    pad_prev = pad_curr;
    if (pad->stat == 0) pad_curr = ~pad->btn;
    else pad_curr = 0;
    pad_trig = pad_curr & ~pad_prev;
}

void spawn_target(void) {
    tx = 40 + (rand() % 240);
    ty = 40 + (rand() % 130);
    target_timer = (difficulty == 0) ? 180 : ((difficulty == 1) ? 110 : 75);
}

void start_round(void) {
    hits = 0;
    max_ammo = (weapon == 0) ? 8 : 5;
    ammo = max_ammo;
    cx = 160;
    cy = 120;
    recoil_y = 0;
    recoil_gun = 0;
    reload_timer = 0;
    spawn_target();
}

const char* get_btn_name(u_short btn) {
    if (btn & PAD_CROSS)    return "КРЕСТ (Х)";
    if (btn & PAD_CIRCLE)   return "КРУГ (О)";
    if (btn & PAD_SQUARE)   return "КВАДРАТ";
    if (btn & PAD_TRIANGLE) return "ТРЕУГОЛЬНИК";
    if (btn & PAD_R1)       return "КНОПКА Р1";
    if (btn & PAD_R2)       return "КНОПКА Р2";
    if (btn & PAD_L1)       return "КНОПКА Л1";
    if (btn & PAD_L2)       return "КНОПКА Л2";
    if (btn & PAD_UP)       return "СТРЕЛКА ВВЕРХ";
    if (btn & PAD_DOWN)     return "СТРЕЛКА ВНИЗ";
    if (btn & PAD_LEFT)     return "СТРЕЛКА ВЛЕВО";
    if (btn & PAD_RIGHT)    return "СТРЕЛКА ВПРАВО";
    return "ДРУГАЯ";
}
int main(void) {
    char buf[64];
    init_system();

    while (1) {
        frame_cnt++;
        read_pad();

        ClearOTagR(ot[db], OT_LEN);
        nextpri = pribuff[db];

        // 1. ГЛАВНОЕ МЕНЮ: Т [Мишень] Р
        if (state == ST_TITLE) {
            draw_text(132, 62, "Т", 255, 255, 255);
            draw_rect(146, 52, 28, 28, 220, 40, 40);
            draw_rect(152, 58, 16, 16, 240, 240, 240);
            draw_rect(157, 63, 6, 6, 220, 40, 40);
            draw_text(182, 62, "Р", 255, 255, 255);

            if ((frame_cnt / 20) % 2 == 0) {
                draw_text(115, 120, "НАЖМИТЕ СТАРТ", 255, 230, 80);
            }
            draw_text(75, 200, "(^) НАСТРОЙКА УПРАВЛЕНИЯ", 180, 190, 210);

            if (pad_trig & PAD_START) {
                state = ST_DIFFICULTY;
                menu_idx = 0;
            }
            if (pad_trig & PAD_TRIANGLE) {
                prev_state = ST_TITLE;
                state = ST_CONTROLS;
                menu_idx = 0;
            }
        }

        // 2. ВЫБОР СЛОЖНОСТИ
        else if (state == ST_DIFFICULTY) {
            draw_text(30, 30, "ВЫБОР СЛОЖНОСТИ:", 255, 230, 80);
            draw_text(30, 60, menu_idx == 0 ? "> ЛЕГКИЙ (БЕЗ ОТДАЧИ)" : "  ЛЕГКИЙ (БЕЗ ОТДАЧИ)", 255, 255, 255);
            draw_text(30, 80, menu_idx == 1 ? "> СРЕДНИЙ (ТЯЖЕЛЫЙ ПРИЦЕЛ)" : "  СРЕДНИЙ (ТЯЖЕЛЫЙ ПРИЦЕЛ)", 255, 255, 255);
            draw_text(30, 100, menu_idx == 2 ? "> СЛОЖНЫЙ (ДЫХАНИЕ И КАЧКА)" : "  СЛОЖНЫЙ (ДЫХАНИЕ И КАЧКА)", 255, 255, 255);

            draw_text(20, 210, "(Х) ДАЛЕЕ   (О) НАЗАД   (^) КНОПКИ", 180, 190, 210);

            if (pad_trig & PAD_UP)   menu_idx = (menu_idx + 2) % 3;
            if (pad_trig & PAD_DOWN) menu_idx = (menu_idx + 1) % 3;
            if (pad_trig & PAD_CROSS) {
                difficulty = menu_idx;
                state = ST_WEAPON;
                menu_idx = 0;
            }
            if (pad_trig & PAD_CIRCLE) state = ST_TITLE;
            if (pad_trig & PAD_TRIANGLE) {
                prev_state = ST_DIFFICULTY;
                state = ST_CONTROLS;
                menu_idx = 0;
            }
        }

        // 3. ВЫБОР ОРУЖИЯ
        else if (state == ST_WEAPON) {
            draw_text(30, 30, "ВЫБОР ОРУЖИЯ:", 255, 230, 80);
            draw_text(30, 60, menu_idx == 0 ? "> ПИСТОЛЕТ-ПРИСТАВКА (8 ПАТР.)" : "  ПИСТОЛЕТ-ПРИСТАВКА (8 ПАТР.)", 255, 255, 255);
            draw_text(30, 80, menu_idx == 1 ? "> СНАЙПЕРСКАЯ ВИНТОВКА (5 ПАТР.)" : "  СНАЙПЕРСКАЯ ВИНТОВКА (5 ПАТР.)", 255, 255, 255);

            draw_text(20, 210, "(Х) ДАЛЕЕ   (О) НАЗАД   (^) КНОПКИ", 180, 190, 210);

            if (pad_trig & (PAD_LEFT | PAD_UP))    menu_idx = 0;
            if (pad_trig & (PAD_RIGHT | PAD_DOWN)) menu_idx = 1;
            if (pad_trig & PAD_CROSS) {
                weapon = menu_idx;
                state = ST_TUTORIAL;
            }
            if (pad_trig & PAD_CIRCLE) state = ST_DIFFICULTY;
            if (pad_trig & PAD_TRIANGLE) {
                prev_state = ST_WEAPON;
                state = ST_CONTROLS;
                menu_idx = 0;
            }
        }

        // 4. ЭКРАН НАСТРОЙКИ УПРАВЛЕНИЯ С МИГАНИЕМ
        else if (state == ST_CONTROLS) {
            draw_text(30, 25, "НАСТРОЙКА УПРАВЛЕНИЯ:", 255, 230, 80);
            u_short* keys[6] = {&key_shoot, &key_aim, &key_up, &key_down, &key_left, &key_right};
            const char* names[6] = {"ОГОНЬ", "ПРИЦЕЛ", "ВВЕРХ", "ВНИЗ", "ВЛЕВО", "ВПРАВО"};

            for (int i = 0; i < 6; i++) {
                int row_y = 50 + i * 20;
                if (remap_active && remap_slot == i) {
                    if ((frame_cnt / 6) % 2 == 0) {
                        sprintf(buf, "> %s: ЖМИТЕ КНОПКУ (%d)", names[i], (remap_timer / 60) + 1);
                        draw_text(30, row_y, buf, 255, 80, 80);
                    }
                } else {
                    sprintf(buf, "%s %s: %s", (menu_idx == i ? ">" : " "), names[i], get_btn_name(*keys[i]));
                    draw_text(30, row_y, buf, 255, 255, 255);
                }
            }

            if (remap_active) {
                remap_timer--;
                u_short pressed = pad_trig & ~PAD_START;
                if (pressed != 0) {
                    *keys[remap_slot] = pressed;
                    remap_active = 0;
                } else if (remap_timer <= 0) {
                    remap_active = 0;
                }
            } else {
                draw_text(30, 210, "(Х) ИЗМЕНИТЬ   (О) НАЗАД", 180, 190, 210);
                if (pad_trig & PAD_UP)   menu_idx = (menu_idx + 5) % 6;
                if (pad_trig & PAD_DOWN) menu_idx = (menu_idx + 1) % 6;
                if (pad_trig & PAD_CROSS) {
                    remap_active = 1;
                    remap_slot = menu_idx;
                    remap_timer = 300;
                }
                if (pad_trig & PAD_CIRCLE) state = prev_state;
            }
        }

        // 5. ОБУЧЕНИЕ ХВАТУ ГЕЙМПАДА БОКОМ
        else if (state == ST_TUTORIAL) {
            draw_text(30, 20, "КАК ДЕРЖАТЬ ГЕЙМПАД:", 255, 230, 80);

            draw_rect(120, 40, 70, 40, 120, 120, 130);
            draw_rect(128, 53, 18, 18, 50, 50, 55);
            draw_rect(185, 35, 14, 8, 220, 60, 60);
            draw_rect(170, 60, 10, 10, 60, 140, 220);

            draw_text(20, 95,  "1. ПОВЕРНИ ГЕЙМПАД НАПРАВО", 255, 255, 255);
            draw_text(20, 110, "   (КРЕСТОВИНА СМОТРИТ ВЛЕВО)", 200, 200, 200);
            draw_text(20, 130, "2. УКАЗАТЕЛЬНЫЙ НА Р2 - ПРИЦЕЛ", 255, 255, 255);
            draw_text(20, 150, "3. БОЛЬШОЙ ПАЛЕЦ НА Х - ОГОНЬ", 255, 255, 255);

            if ((frame_cnt / 20) % 2 == 0) {
                draw_text(55, 195, "НАЖМИТЕ СТАРТ ЧТОБЫ НАЧАТЬ", 255, 230, 80);
            }

            if (pad_trig & PAD_START) {
                start_round();
                state = ST_GAME;
            }
            if (pad_trig & PAD_CIRCLE) state = ST_WEAPON;
        }

        // 6. ИГРОВОЙ ПРОЦЕСС (ТИР)
        else if (state == ST_GAME) {
            int aiming = (pad_curr & key_aim) ? 1 : 0;
            int speed = aiming ? 2 : 4;

            if (pad_curr & key_up)    cy -= speed;
            if (pad_curr & key_down)  cy += speed;
            if (pad_curr & key_left)  cx -= speed;
            if (pad_curr & key_right) cx += speed;

            if (difficulty == 2) {
                breath_tick++;
                if ((breath_tick % 4) == 0) {
                    cx += ((breath_tick / 16) % 2 == 0) ? 1 : -1;
                    cy += ((breath_tick / 12) % 2 == 0) ? 1 : -1;
                }
            }

            if (recoil_y > 0) recoil_y--;
            if (recoil_gun > 0) recoil_gun--;

            if (cx < 10) cx = 10;
            if (cx > SCREEN_W - 10) cx = SCREEN_W - 10;
            if (cy < 10) cy = 10;
            if (cy > SCREEN_H - 10) cy = SCREEN_H - 10;

            if (reload_timer > 0) {
                reload_timer--;
                if (reload_timer == 0) ammo = max_ammo;
            } else if ((pad_trig & key_reload) || (ammo == 0 && (pad_trig & key_shoot))) {
                reload_timer = 45;
            }

            if ((pad_trig & key_shoot) && ammo > 0 && reload_timer == 0) {
                ammo--;
                recoil_gun = 10;

                if (difficulty == 1) recoil_y = 12;
                if (difficulty == 2) recoil_y = 20;

                int hit_box = (aiming && weapon == 1) ? 24 : 16;
                int real_cy = cy - recoil_y;
                if (abs(cx - tx) < hit_box && abs(real_cy - ty) < hit_box) {
                    hits++;
                    if (hits >= 15) {
                        state = ST_WIN;
                    } else {
                        spawn_target();
                    }
                }
            }

            if (difficulty > 0) {
                target_timer--;
                if (target_timer <= 0) spawn_target();
            }

            int t_size = (aiming && weapon == 1) ? 36 : (aiming ? 26 : 20);
            draw_rect(tx - t_size/2, ty - t_size/2, t_size, t_size, 230, 50, 50);
            draw_rect(tx - t_size/4, ty - t_size/4, t_size/2, t_size/2, 250, 250, 250);

            int gun_y = 185 + recoil_gun + (reload_timer > 0 ? 35 : 0);
            if (!aiming || weapon == 0) {
                draw_rect(145, gun_y, 30, 55, 70, 75, 90);
            }

            int draw_cy = cy - recoil_y;
            draw_rect(cx - 8, draw_cy - 1, 16, 2, 50, 255, 50);
            draw_rect(cx - 1, draw_cy - 8, 2, 16, 50, 255, 50);

            sprintf(buf, "ЦЕЛЬ: %d / 15", hits);
            draw_text(16, 16, buf, 255, 255, 255);

            if (reload_timer > 0) {
                draw_text(185, 215, "ПЕРЕЗАРЯДКА...", 255, 100, 100);
            } else {
                sprintf(buf, "ПАТРОНЫ: %d / БЕЗЛ", ammo);
                draw_text(185, 215, buf, 255, 230, 80);
            }
        }

        // 7. ЭКРАН ПОБЕДЫ
        else if (state == ST_WIN) {
            draw_text(55, 80, "ПОБЕДА! ВСЕ 15 ЦЕЛЕЙ СБИТО!", 100, 255, 120);
            draw_text(75, 130, "(Х) СЫГРАТЬ ЕЩЕ РАЗ", 255, 255, 255);
            draw_text(75, 150, "(О) В ГЛАВНОЕ МЕНЮ", 255, 255, 255);

            if (pad_trig & PAD_CROSS) {
                start_round();
                state = ST_GAME;
            }
            if (pad_trig & PAD_CIRCLE) {
                state = ST_TITLE;
            }
        }

        DrawSync(0);
        VSync(0);

        db = !db;
        PutDispEnv(&disp[db]);
        PutDrawEnv(&draw[db]);
        DrawOTag(ot[db] + OT_LEN - 1);
    }
    return 0;
}
