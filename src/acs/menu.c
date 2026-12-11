#include <door.h>
#include <input.h>
#include <state.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static const char *const items[] = {"Open door", "Item 2", "Item 3", "Exit"};
static const uint8_t     item_count = sizeof(items) / sizeof(items[0]);

static uint32_t door_tenths_left(void) {
    return (door_remaining_ms() + 99u) / 100u;
}

static void menu_render(uint8_t selected, uint32_t tenths_left) {
    printf("\033[2J\033[H");
    printf("\nAdmin panel\n\n");

    if (door_is_open()) {
        printf(
            "Door: OPEN [%u.%us]\n\n",
            (unsigned)(tenths_left / 10u),
            (unsigned)(tenths_left % 10u)
        );
    } else {
        printf("Door: CLOSED\n\n");
    }

    for (uint8_t i = 0; i < item_count; i++) {
        if (i == selected) {
            printf(BG BLACK " > %-20s " RESET "\n", items[i]);
        } else {
            printf("   %s\n", items[i]);
        }
    }

    fflush(stdout);
}

static Screen menu_run(void) {
    uint8_t  selected = 0;
    uint32_t shown_tenths = door_tenths_left();

    menu_render(selected, shown_tenths);

    for (;;) {
        Input input = input_poll();
        door_update();

        bool dirty = false;

        switch (input) {
            case INPUT_UP:
                selected = (selected + item_count - 1) % item_count;
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % item_count;
                dirty = true;
                break;
            case INPUT_SELECT:
                if (selected == 0) {
                    door_open();
                    dirty = true;
                } else if (selected == item_count - 1) {
                    return SCREEN_DONE;
                }
                break;
            case INPUT_QUIT:
                return SCREEN_DONE;
            default:
                break;
        }

        uint32_t tenths_left = door_tenths_left();
        if (tenths_left != shown_tenths) {
            shown_tenths = tenths_left;
            dirty = true;
        }

        if (dirty) {
            menu_render(selected, tenths_left);
        }
    }
}

ScreenHandler menu = {.run = menu_run};
