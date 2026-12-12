/* Copyright 2022-2024 Vulcalien
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "scene.h"

#include "generator.h"
#include "furniture.h"
#include "screen.h"
#include "storage.h"
#include "sound.h"
#include "title-bg.h"

#define LOAD_GAME   (0)
#define NEW_GAME    (1)
#define OPTIONS     (2)
#define HOW_TO_PLAY (3)
#define ABOUT       (4)

static i8 selected;
static bool can_load;
static bool checksum_verified;

THUMB
static void start_init(u8 flags) {
    // load the original title background (tiles + palette row 13)
    for(u32 i = 0; i < 16; i++)
        screen_set_bg_palette_color(TITLE_BG_PALETTE, i, title_bg_palette[i]);
    memory_copy_32(
        display_charblock(1) + TITLE_BG_TILE_OFFSET * 16,
        title_bg_tiles,
        sizeof(title_bg_tiles)
    );

    // hide any sprite left over from the game
    sprite_hide(-1);

    can_load = storage_check();

    if(can_load) {
        selected = LOAD_GAME;

        checksum_verified = storage_verify_checksum();
        storage_srand();

        storage_load_options();
    } else {
        selected = NEW_GAME;
    }
}

THUMB
static void start_tick(void) {
    if(input_repeat(KEY_UP))
        selected--;
    if(input_repeat(KEY_DOWN))
        selected++;

    if(selected < (can_load ? LOAD_GAME : NEW_GAME))
        selected = ABOUT;
    else if(selected > ABOUT)
        selected = (can_load ? LOAD_GAME : NEW_GAME);

    if(input_press(KEY_A) || input_press(KEY_B)) {
        switch(selected) {
            case LOAD_GAME:
                SOUND_PLAY(sound_start);

                // add 'tick_count' to current random seed
                random_seed(tick_count + random_seed(0));

                storage_load();
                set_scene(&scene_game, 7);
                break;

            case NEW_GAME:
                SOUND_PLAY(sound_start);

                // add 'tick_count' to current random seed
                random_seed(tick_count + random_seed(0));

                generate_levels();

                gametime = 0;
                score = 0;

                current_level = 3;

                chest_count = 0;
                for(u32 i = 0; i < CHEST_LIMIT; i++)
                    chest_inventories[i].size = 0;

                set_scene(&scene_game, 7);
                break;

            case OPTIONS:
                set_scene(&scene_options, 1);
                break;

            case HOW_TO_PLAY:
                set_scene(&scene_instructions, 0);
                break;

            case ABOUT:
                set_scene(&scene_about, 0);
                break;
        }
    }
}

// Minecraft-style button: a framed bar with centered text
#define BTN_X 7
#define BTN_W 16

THUMB
static void draw_button(const char *text, u32 id, u32 y) {
    const bool sel = (selected == (i8) id);

    // bar background and side borders
    BG3_TILEMAP[BTN_X + y * 32] = 98 | 0 << 10 | 6 << 12;
    for(u32 x = 1; x < BTN_W - 1; x++)
        BG3_TILEMAP[(BTN_X + x) + y * 32] = 99 | 6 << 12;
    BG3_TILEMAP[(BTN_X + BTN_W - 1) + y * 32] = 98 | 1 << 10 | 6 << 12;

    // centered label
    u32 len = 0;
    while(text[len] != '\0')
        len++;
    screen_write(text, 7 - sel, BTN_X + (BTN_W - len) / 2, y);

    if(sel) {
        screen_write(">", 6, BTN_X + 1, y);
        screen_write("<", 6, BTN_X + BTN_W - 2, y);
    }
}

THUMB
static void start_draw(void) {
    // draw background
    for(u32 y = 0; y < 20; y++)
        for(u32 x = 0; x < 30; x++)
            BG3_TILEMAP[x + y * 32] = title_bg_map[y][x] |
                                      TITLE_BG_PALETTE << 12;

    // draw logo
    for(u32 y = 0; y < 2; y++) {
        for(u32 x = 0; x < 14; x++) {
            const u16 tile = (1 + (x + y * 14)) | 2 << 12;
            BG3_TILEMAP[(x + 8) + (y + 3) * 32] = tile;
        }
    }

    if(can_load) {
        draw_button("CONTINUE WORLD", LOAD_GAME, 7);
        if(!checksum_verified)
            screen_write("(!) INVALID CHECKSUM", 2, 5, 18);
    }
    draw_button("NEW WORLD",    NEW_GAME,    9);
    draw_button("OPTIONS",      OPTIONS,     11);
    draw_button("HOW TO PLAY",  HOW_TO_PLAY, 13);
    draw_button("ABOUT",        ABOUT,       15);

    screen_write("V2.0", 1, 26, 19);
}

const struct Scene scene_start = {
    .init = start_init,

    .tick = start_tick,
    .draw = start_draw
};
