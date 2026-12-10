#include <input.h>
#include <state.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static void menu_render(const char *const *items, uint8_t item_count, uint8_t selected) {
    printf("\033[2J\033[H");
    printf("\nAdmin panel\n\n");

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
    static const char *const items[] = {"Item 1", "Item 2", "Item 3"};
    const uint8_t            item_count = sizeof(items) / sizeof(items[0]);
    uint8_t                  selected = 0;
    bool                     running = true;

    menu_render(items, item_count, selected);

    while (running) {
        switch (input_poll()) {
            case INPUT_UP:
                selected = (selected + item_count - 1) % item_count;
                menu_render(items, item_count, selected);
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % item_count;
                menu_render(items, item_count, selected);
                break;
            case INPUT_SELECT:
                running = false;
                break;
            case INPUT_QUIT:
                return SCREEN_DONE;
            default:
                break;
        }
    }

    return SCREEN_MENU;
}

ScreenHandler menu = {.run = menu_run};
