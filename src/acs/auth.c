#include <app.h>
#include <stdio.h>

static void wait_for_enter(void) {
    for (;;) {
        Input input = input_poll();
        if (input == INPUT_SELECT || input == INPUT_QUIT) {
            return;
        }
    }
}

static void print_cards(const CardRegistry *cards) {
    if (cards->count == 0) {
        printf("No cards.\n\n");
        return;
    }

    for (size_t i = 0; i < cards->count; i++) {
        const Card *card = &cards->items[i];
        printf(
            "  - %s | %s | %s | %s\n",
            card->id,
            card->name,
            card->authorized ? "authorized" : "not authorized",
            card->created_at
        );
    }
    printf("\n");
}

enum { AUTH_CREATE, AUTH_CHANGE, AUTH_REMOVE, AUTH_BACK, AUTH_COUNT };

static const char *const auth_items[AUTH_COUNT] = {
    "Create new card",
    "Change authorization",
    "Remove card",
    "Go back",
};

static void auth_render(const CardRegistry *cards, uint8_t selected) {
    ui_clear();
    ui_title("Authorization");
    print_cards(cards);

    for (uint8_t i = 0; i < AUTH_COUNT; i++) {
        ui_item(auth_items[i], i == selected);
    }

    ui_flush();
}

static void card_create_screen(CardRegistry *cards) {
    char name[CARD_NAME_LEN] = {0};

    ui_clear();
    ui_title("Create new card");
    printf("Card name: ");
    ui_flush();

    if (!input_line(name, sizeof(name)) || name[0] == '\0') {
        return;
    }

    if (!cards_add(cards, name)) {
        printf(RED "\nCould not add the card.\n" RESET);
        printf("Press Enter to go back.\n");
        ui_flush();
        wait_for_enter();
    }
}

static void card_change_auth_screen(CardRegistry *cards) {
    uint8_t selected = 0;
    bool    dirty = true;

    for (;;) {
        size_t count = cards->count;

        if (dirty) {
            ui_clear();
            ui_title("Change authorization");

            if (count == 0) {
                printf("No cards.\n\n");
            } else {
                for (size_t i = 0; i < count; i++) {
                    char label[CARD_ID_LEN + CARD_NAME_LEN + 32];
                    snprintf(
                        label,
                        sizeof(label),
                        "%s | %s [%s]",
                        cards->items[i].id,
                        cards->items[i].name,
                        cards->items[i].authorized ? "authorized" : "not authorized"
                    );
                    ui_item(label, selected == i);
                }
                printf("\n");
            }

            ui_item("Go back", selected == count);
            ui_flush();
            dirty = false;
        }

        uint8_t item_count = (uint8_t)(count + 1);

        switch (input_poll()) {
            case INPUT_UP:
                selected = (uint8_t)((selected + item_count - 1) % item_count);
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (uint8_t)((selected + 1) % item_count);
                dirty = true;
                break;
            case INPUT_SELECT:
                if (selected < count) {
                    cards_set_authorized(cards, selected, !cards->items[selected].authorized);
                    dirty = true;
                } else {
                    return;
                }
                break;
            case INPUT_QUIT:
                return;
            default:
                break;
        }
    }
}

static void card_remove_screen(CardRegistry *cards) {
    uint8_t selected = 0;
    bool    dirty = true;

    for (;;) {
        size_t count = cards->count;

        if (dirty) {
            ui_clear();
            ui_title("Remove card");

            if (count == 0) {
                printf("No cards to remove.\n\n");
            } else {
                for (size_t i = 0; i < count; i++) {
                    char label[CARD_ID_LEN + CARD_NAME_LEN + 8];
                    snprintf(
                        label,
                        sizeof(label),
                        "%s | %s",
                        cards->items[i].id,
                        cards->items[i].name
                    );
                    ui_item(label, selected == i);
                }
                printf("\n");
            }

            ui_item("Go back", selected == count);
            ui_flush();
            dirty = false;
        }

        uint8_t item_count = (uint8_t)(count + 1);

        switch (input_poll()) {
            case INPUT_UP:
                selected = (uint8_t)((selected + item_count - 1) % item_count);
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (uint8_t)((selected + 1) % item_count);
                dirty = true;
                break;
            case INPUT_SELECT:
                if (selected < count) {
                    cards_remove(cards, selected);
                    if (count == 1) {
                        selected = 0;
                    } else if (selected >= count - 1) {
                        selected = (uint8_t)(count - 2);
                    }
                    dirty = true;
                } else {
                    return;
                }
                break;
            case INPUT_QUIT:
                return;
            default:
                break;
        }
    }
}

void card_test_screen(CardRegistry *cards) {
    char query[CARD_NAME_LEN] = {0};

    ui_clear();
    ui_title("Simulate card scan");
    printf("Card number or name: ");
    ui_flush();

    if (!input_line(query, sizeof(query)) || query[0] == '\0') {
        return;
    }

    Card *card = cards_find(cards, query);

    ui_clear();
    ui_title("Simulate card scan");
    printf("> %s\n\n", query);

    if (card == NULL) {
        printf(RED "Access denied: unknown card.\n" RESET);
    } else if (card->authorized) {
        printf(GREEN "Access granted: card is authorized.\n" RESET);
    } else {
        printf(RED "Access denied: card is not authorized.\n" RESET);
    }

    printf("\nPress Enter to go back.\n");
    ui_flush();

    wait_for_enter();
}

Screen auth_run(CardRegistry *cards) {
    uint8_t selected = 0;
    bool    dirty = true;

    for (;;) {
        if (dirty) {
            auth_render(cards, selected);
            dirty = false;
        }

        switch (input_poll()) {
            case INPUT_UP:
                selected = (uint8_t)((selected + AUTH_COUNT - 1) % AUTH_COUNT);
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (uint8_t)((selected + 1) % AUTH_COUNT);
                dirty = true;
                break;
            case INPUT_SELECT:
                switch (selected) {
                    case AUTH_CREATE:
                        card_create_screen(cards);
                        dirty = true;
                        break;
                    case AUTH_CHANGE:
                        card_change_auth_screen(cards);
                        dirty = true;
                        break;
                    case AUTH_REMOVE:
                        card_remove_screen(cards);
                        dirty = true;
                        break;
                    case AUTH_BACK:
                        return SCREEN_MENU;
                    default:
                        break;
                }
                break;
            case INPUT_QUIT:
                return SCREEN_MENU;
            default:
                break;
        }
    }
}
