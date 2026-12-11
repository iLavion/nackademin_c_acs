#include <app.h>
#include <stdio.h>

#define DOOR_OPEN_MS 5000u

static void door_open(Door *door) {
    door->opened = true;
    door->opened_at = platform_ticks_ms();
}

static bool door_is_open(const Door *door) {
    return door->opened && platform_ticks_ms() - door->opened_at < DOOR_OPEN_MS;
}

static uint32_t door_tenths_left(const Door *door) {
    if (!door->opened) {
        return 0;
    }

    uint32_t elapsed = platform_ticks_ms() - door->opened_at;
    return elapsed >= DOOR_OPEN_MS ? 0 : (DOOR_OPEN_MS - elapsed + 99u) / 100u;
}

enum { ITEM_OPEN_DOOR, ITEM_AUTHORIZATION, ITEM_SCAN, ITEM_EXIT, ITEM_COUNT };

static void
menu_render(const Door *door, const CardRegistry *cards, size_t selected, uint32_t tenths_left) {
    const char *const items[ITEM_COUNT] = {
        "Open door",
        "Authorization",
        "Simulate scan",
        "Exit",
    };

    ui_clear();
    ui_title("Admin panel");

    if (cards->load_failed) {
        printf(
            YELLOW "Could not read cards.json sooo starting with a new empty registry\n\n" RESET
        );
    }
    if (cards->malformed_count > 0) {
        printf(YELLOW "Malformed card entries found: %zu\n\n" RESET, cards->malformed_count);
    }

    if (door_is_open(door)) {
        printf(
            GREEN "Door: OPEN [%u.%us]\n\n" RESET,
            (unsigned)(tenths_left / 10u),
            (unsigned)(tenths_left % 10u)
        );
    } else {
        printf(RED "Door: CLOSED\n\n" RESET);
    }

    for (size_t i = 0; i < ITEM_COUNT; i++) {
        ui_item(items[i], i == selected);
    }

    ui_flush();
}

Screen menu_run(Door *door, CardRegistry *cards) {
    size_t   selected = 0;
    uint32_t shown_tenths = door_tenths_left(door);

    menu_render(door, cards, selected, shown_tenths);

    for (;;) {
        Input input = input_poll();

        bool dirty = false;

        switch (input) {
            case INPUT_UP:
                selected = (selected + ITEM_COUNT - 1) % ITEM_COUNT;
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % ITEM_COUNT;
                dirty = true;
                break;
            case INPUT_SELECT:
                switch (selected) {
                    case ITEM_OPEN_DOOR:
                        door_open(door);
                        dirty = true;
                        break;
                    case ITEM_AUTHORIZATION:
                        return SCREEN_AUTH;
                    case ITEM_SCAN:
                        card_test_screen(cards);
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

        uint32_t tenths_left = door_tenths_left(door);
        if (tenths_left != shown_tenths) {
            shown_tenths = tenths_left;
            dirty = true;
        }

        if (dirty) {
            menu_render(door, cards, selected, tenths_left);
        }
    }
}
