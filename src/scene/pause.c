/* Copyright 2022 Vulcalien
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

#include "screen.h"
#include "storage.h"
#include "sound.h"

#define OPT_RESUME     (0)
#define OPT_SAVE       (1)
#define OPT_SAVE_QUIT  (2)

static u8 selected;
static u8 pending;     // 0 = nothing, 1 = save, 2 = save and quit
static u8 saved_timer; // frames left to show "WORLD SAVED!"

THUMB
static void pause_init(u8 flags) {
    selected = OPT_RESUME;
    saved_timer = 0;

    // auto-save every time the menu is opened
    pending = 1;
}

THUMB
static void pause_tick(void) {
    // do the actual saving one frame after "SAVING..." was drawn
    if(pending) {
        storage_save(); // stores the player position as well
        SOUND_PLAY(sound_start);

        if(pending == 2) {
            pending = 0;
            // back to the title screen (init re-checks the save file)
            set_scene(&scene_start, 1);
        } else {
            pending = 0;
            saved_timer = 90;
        }
        return;
    }

    if(saved_timer > 0)
        saved_timer--;

    if(input_press(KEY_START)) {
        set_scene(&scene_game, 1);
        return;
    }

    if(input_repeat(KEY_UP))
        selected = (selected == 0) ? OPT_SAVE_QUIT : selected - 1;
    if(input_repeat(KEY_DOWN))
        selected = (selected == OPT_SAVE_QUIT) ? 0 : selected + 1;

    if(input_press(KEY_A)) {
        switch(selected) {
            case OPT_RESUME:
                set_scene(&scene_game, 1);
                break;
            case OPT_SAVE:
                pending = 1;
                break;
            case OPT_SAVE_QUIT:
                pending = 2;
                break;
        }
    }
}

#define PAUSE_BTN(text, id, x, y) do {\
    screen_write((text), 7 - (selected == (id)), (x), (y));\
    if(selected == (id)) {\
        screen_write(">", 6, (x) - 2, (y));\
        screen_write("<", 6, (x) + sizeof(text), (y));\
    }\
} while(0)

THUMB
static void pause_draw(void) {
    const u8 pause_x = 5;
    const u8 pause_y = 4;
    const u8 pause_w = 20;
    const u8 pause_h = 11;

    screen_draw_frame("GAME MENU", pause_x, pause_y, pause_w, pause_h);

    screen_write("TIME:", 6, pause_x + 1, pause_y + 1);
    screen_write_time(gametime, 10, pause_x + 6, pause_y + 1);

    screen_write("SCORE:", 6, pause_x + 1, pause_y + 2);
    SCREEN_WRITE_NUMBER(score, 10, 10, false, 10, pause_x + 7, pause_y + 2);

    PAUSE_BTN("BACK TO GAME",   OPT_RESUME,    pause_x + 4, pause_y + 4);
    PAUSE_BTN("SAVE WORLD",     OPT_SAVE,      pause_x + 5, pause_y + 6);
    PAUSE_BTN("SAVE AND QUIT",  OPT_SAVE_QUIT, pause_x + 3, pause_y + 8);

    if(pending)
        screen_write("SAVING...", 8, pause_x + 5, pause_y + 10);
    else if(saved_timer > 0)
        screen_write("WORLD SAVED!", 8, pause_x + 4, pause_y + 10);
}

const struct Scene scene_pause = {
    .init = pause_init,

    .tick = pause_tick,
    .draw = pause_draw
};
