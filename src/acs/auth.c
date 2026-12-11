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

static void show_failure(const char *title, const char *message) {
    ui_clear();
    ui_title(title);
    printf(RED "%s\n" RESET, message);
    printf("\nPress Enter to go back.\n");
    ui_flush();
    wait_for_enter();
}

static void print_cards(const CardRegistry *cards) {
    if (cards->count == 0) {
        printf("No cards.\n\n");
        return;
    }

    size_t malformed = 0;

    for (size_t i = 0; i < cards->count; i++) {
        const Card *card = &cards->items[i];

        if (card->malformed) {
            malformed++;
            printf("  - " YELLOW "[malformed card #%zu]" RESET "\n", malformed);
            continue;
        }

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

static void auth_render(const CardRegistry *cards, size_t selected) {
    const char *const auth_items[AUTH_COUNT] = {
        "Create new card",
        "Change authorization",
        "Remove card",
        "Go back",
    };

    ui_clear();
    ui_title("Authorization");
    print_cards(cards);

    for (size_t i = 0; i < AUTH_COUNT; i++) {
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
        show_failure("Create new card", "Could not add the card.");
    }
}

static size_t count_valid(const CardRegistry *cards) {
    size_t total = 0;

    for (size_t i = 0; i < cards->count; i++) {
        if (!cards->items[i].malformed) {
            total++;
        }
    }
    return total;
}

static size_t nth_valid_index(const CardRegistry *cards, size_t n) {
    size_t seen = 0;

    for (size_t i = 0; i < cards->count; i++) {
        if (cards->items[i].malformed) {
            continue;
        }
        if (seen == n) {
            return i;
        }
        seen++;
    }
    return cards->count;
}

static void card_change_auth_screen(CardRegistry *cards) {
    size_t selected = 0;
    bool   dirty = true;

    for (;;) {
        size_t count = cards->count;
        size_t valid = count_valid(cards);

        if (dirty) {
            ui_clear();
            ui_title("Change authorization");

            if (valid == 0) {
                printf("No valid cards.\n\n");
            } else {
                size_t shown = 0;

                for (size_t i = 0; i < count; i++) {
                    if (cards->items[i].malformed) {
                        continue;
                    }

                    char label[CARD_ID_LEN + CARD_NAME_LEN + 32];
                    snprintf(
                        label,
                        sizeof(label),
                        "%s | %s [%s]",
                        cards->items[i].id,
                        cards->items[i].name,
                        cards->items[i].authorized ? "authorized" : "not authorized"
                    );
                    ui_item(label, selected == shown);
                    shown++;
                }
                printf("\n");
            }

            ui_item("Go back", selected == valid);
            ui_flush();
            dirty = false;
        }

        size_t item_count = valid + 1;

        switch (input_poll()) {
            case INPUT_UP:
                selected = (selected + item_count - 1) % item_count;
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % item_count;
                dirty = true;
                break;
            case INPUT_SELECT:
                if (selected < valid) {
                    size_t index = nth_valid_index(cards, selected);
                    if (index >= cards->count) {
                        return;
                    }
                    bool authorized = !cards->items[index].authorized;
                    if (!cards_set_authorized(cards, index, authorized)) {
                        show_failure("Change authorization", "Could not save the card.");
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

static void card_remove_screen(CardRegistry *cards) {
    size_t selected = 0;
    bool   dirty = true;

    for (;;) {
        size_t count = cards->count;

        if (dirty) {
            ui_clear();
            ui_title("Remove card");

            if (count == 0) {
                printf("No cards to remove.\n\n");
            } else {
                size_t malformed = 0;

                for (size_t i = 0; i < count; i++) {
                    char label[CARD_ID_LEN + CARD_NAME_LEN + 32];

                    if (cards->items[i].malformed) {
                        snprintf(label, sizeof(label), "[malformed card #%zu]", ++malformed);
                    } else {
                        snprintf(
                            label,
                            sizeof(label),
                            "%s | %s",
                            cards->items[i].id,
                            cards->items[i].name
                        );
                    }
                    ui_item(label, selected == i);
                }
                printf("\n");
            }

            ui_item("Go back", selected == count);
            ui_flush();
            dirty = false;
        }

        size_t item_count = count + 1;

        switch (input_poll()) {
            case INPUT_UP:
                selected = (selected + item_count - 1) % item_count;
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % item_count;
                dirty = true;
                break;
            case INPUT_SELECT:
                if (selected < count) {
                    if (!cards_remove(cards, selected)) {
                        show_failure("Remove card", "Could not save the card removal.");
                    } else if (count == 1) {
                        selected = 0;
                    } else if (selected >= count - 1) {
                        selected = count - 2;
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
    size_t selected = 0;
    bool   dirty = true;

    for (;;) {
        if (dirty) {
            auth_render(cards, selected);
            dirty = false;
        }

        switch (input_poll()) {
            case INPUT_UP:
                selected = (selected + AUTH_COUNT - 1) % AUTH_COUNT;
                dirty = true;
                break;
            case INPUT_DOWN:
                selected = (selected + 1) % AUTH_COUNT;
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
