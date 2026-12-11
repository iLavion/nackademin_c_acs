#include <app.h>
#include <stdio.h>

#define DOOR_OPEN_MS 3000u

static bool     door_opened = false;
static uint32_t door_opened_at = 0;

static void door_open(void) {
    door_opened = true;
    door_opened_at = platform_ticks_ms();
}

static bool door_is_open(void) {
    return door_opened && platform_ticks_ms() - door_opened_at < DOOR_OPEN_MS;
}

static uint32_t door_tenths_left(void) {
    if (!door_opened) {
        return 0;
    }

    uint32_t elapsed = platform_ticks_ms() - door_opened_at;
    return elapsed >= DOOR_OPEN_MS ? 0 : (DOOR_OPEN_MS - elapsed + 99u) / 100u;
}

enum { ITEM_OPEN_DOOR, ITEM_AUTHORIZATION, ITEM_TEST, ITEM_EXIT, ITEM_COUNT };

static const char *const items[ITEM_COUNT] = {
    "Open door",
    "Authorization",
    "Test",
    "Exit",
};

static void menu_render(uint8_t selected, uint32_t tenths_left) {
    ui_clear();
    ui_title("Admin panel");

    if (door_is_open()) {
        printf(
            "Door: OPEN [%u.%us]\n\n",
            (unsigned)(tenths_left / 10u),
            (unsigned)(tenths_left % 10u)
        );
    } else {
        printf("Door: CLOSED\n\n");
    }

    for (uint8_t i = 0; i < ITEM_COUNT; i++) {
        ui_item(items[i], i == selected);
    }

    ui_flush();
}

static Screen menu_run(void) {
    uint8_t  selected = 0;
    uint32_t shown_tenths = door_tenths_left();

    menu_render(selected, shown_tenths);

    for (;;) {
        Input input = input_poll();

        bool dirty = false;

        switch (input) {
            case INPUT_UP:
                selected = (uint8_t)((selected + ITEM_COUNT - 1) % ITEM_COUNT);
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (uint8_t)((selected + 1) % ITEM_COUNT);
                dirty = true;
                break;
            case INPUT_SELECT:
                switch (selected) {
                    case ITEM_OPEN_DOOR:
                        door_open();
                        dirty = true;
                        break;
                    case ITEM_AUTHORIZATION:
                        return SCREEN_AUTH;
                    case ITEM_TEST:
                        card_test_screen();
                        dirty = true;
                        break;
                    case ITEM_EXIT:
                        return SCREEN_DONE;
                    default:
                        break;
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
