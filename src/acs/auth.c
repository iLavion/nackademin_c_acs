#include <app.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define CARD_ID_LEN 37
#define CARD_NAME_LEN 64
#define CARD_DATE_LEN 20
#define MAX_CARDS 32

typedef struct {
    char id[CARD_ID_LEN];
    char name[CARD_NAME_LEN];
    char created_at[CARD_DATE_LEN];
} Card;

static Card   cards[MAX_CARDS];
static size_t card_count = 0;

static void make_timestamp(char out[CARD_DATE_LEN]) {
    time_t     now = time(NULL);
    struct tm *tm = localtime(&now);

    if (tm == NULL || strftime(out, CARD_DATE_LEN, "%Y-%m-%d %H:%M:%S", tm) == 0) {
        snprintf(out, CARD_DATE_LEN, "1970-01-01 00:00:00");
    }
}

static const Card *card_at(size_t index) {
    return index < card_count ? &cards[index] : NULL;
}

static void card_add(const char *name) {
    if (card_count >= MAX_CARDS) {
        return;
    }

    Card *card = &cards[card_count++];
    platform_uuid(card->id);
    snprintf(card->name, CARD_NAME_LEN, "%s", name);
    make_timestamp(card->created_at);
}

static void card_remove(size_t index) {
    if (index >= card_count) {
        return;
    }

    for (size_t i = index; i + 1 < card_count; i++) {
        cards[i] = cards[i + 1];
    }
    card_count--;
}

static void card_create_screen(void) {
    char name[CARD_NAME_LEN] = {0};

    ui_clear();
    ui_title("Create new card");
    printf("Type a name, then press Enter (Esc to go back).\n\n");
    printf("Name: ");
    ui_flush();

    if (input_line(name, sizeof(name)) && name[0] != '\0') {
        card_add(name);
    }
}

static void card_remove_screen(void) {
    uint8_t selected = 0;
    bool    dirty = true;

    for (;;) {
        size_t count = card_count;

        if (dirty) {
            ui_clear();
            ui_title("Remove card");

            if (count == 0) {
                printf("No cards to remove.\n\n");
            } else {
                for (size_t i = 0; i < count; i++) {
                    ui_item(card_at(i)->name, selected == i);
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
                    card_remove(selected);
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

static bool card_exists(const char *query) {
    for (size_t i = 0; i < card_count; i++) {
        if (strcmp(cards[i].name, query) == 0 || strcmp(cards[i].id, query) == 0) {
            return true;
        }
    }
    return false;
}

void card_test_screen(void) {
    char query[CARD_NAME_LEN] = {0};

    ui_clear();
    ui_title("Fake Test Card Scan");
    printf("Card name or ID: ");
    ui_flush();

    if (!input_line(query, sizeof(query)) || query[0] == '\0') {
        return;
    }

    bool authorized = card_exists(query);

    ui_clear();
    ui_title("Fake Test Card Scan");
    printf("> %s\n\n", query);
    printf("%s card\n", authorized ? "Access granted" : "Access denied");
    printf("\nPress Enter to go back.\n");
    ui_flush();

    for (;;) {
        Input input = input_poll();
        if (input == INPUT_SELECT || input == INPUT_QUIT) {
            return;
        }
    }
}

enum { AUTH_CREATE, AUTH_REMOVE, AUTH_BACK, AUTH_COUNT };

static const char *const auth_items[AUTH_COUNT] = {
    "Create new card",
    "Remove card",
    "Go back",
};

static void auth_render(uint8_t selected) {
    ui_clear();
    ui_title("Authorization");

    if (card_count == 0) {
        printf("No cards.\n\n");
    } else {
        for (size_t i = 0; i < card_count; i++) {
            printf("  - %s | %s | %s\n", card_at(i)->id, card_at(i)->name, card_at(i)->created_at);
        }
        printf("\n");
    }

    for (uint8_t i = 0; i < AUTH_COUNT; i++) {
        ui_item(auth_items[i], i == selected);
    }

    ui_flush();
}

static Screen auth_run(void) {
    uint8_t selected = 0;
    bool    dirty = true;

    for (;;) {
        if (dirty) {
            auth_render(selected);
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
                if (selected == AUTH_CREATE) {
                    card_create_screen();
                } else if (selected == AUTH_REMOVE) {
                    card_remove_screen();
                } else {
                    return SCREEN_MENU;
                }
                dirty = true;
                break;
            case INPUT_QUIT:
                return SCREEN_MENU;
            default:
                break;
        }
    }
}

ScreenHandler auth = {.run = auth_run};
