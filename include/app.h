#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RESET "\033[0m"
#define BG "\033[47m"
#define BLACK "\033[30m"
#define GREEN "\033[32m"
#define RED "\033[31m"
#define YELLOW "\033[33m"

typedef enum {
    SCREEN_MENU,
    SCREEN_AUTH,
    SCREEN_DONE,
} Screen;

typedef enum {
    INPUT_NONE,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_SELECT,
    INPUT_QUIT
} Input;

typedef enum {
    INPUT_KEY_NONE,
    INPUT_KEY_CHAR,
    INPUT_KEY_UP,
    INPUT_KEY_DOWN,
    INPUT_KEY_LEFT,
    INPUT_KEY_RIGHT,
    INPUT_KEY_ENTER,
    INPUT_KEY_BACKSPACE,
    INPUT_KEY_ESCAPE
} InputKeyType;

typedef struct {
    InputKeyType type;
    char         ch;
} InputKey;

typedef struct InputState InputState;

InputState *input_init(void);
void input_shutdown(InputState *state);
Input input_poll(void);
InputKey input_read_key(void);
bool input_line(char *buffer, size_t size);

uint32_t platform_ticks_ms(void);
void platform_cursor_hide(void);
void platform_cursor_show(void);
void platform_uuid(char out[37]);
void platform_exec_dir(char *out, size_t size);
void platform_make_dir(const char *path);

void ui_clear(void);
void ui_title(const char *title);
void ui_item(const char *label, bool selected);
void ui_flush(void);

#define CARD_ID_LEN 37
#define CARD_NAME_LEN 64
#define CARD_DATE_LEN 20

typedef struct {
    char id[CARD_ID_LEN];
    char name[CARD_NAME_LEN];
    char created_at[CARD_DATE_LEN];
    bool authorized;
    bool malformed;
} Card;

typedef struct {
    Card  *items;
    size_t count;
    size_t capacity;
    size_t malformed_count;
    bool   load_failed;
} CardRegistry;

bool cards_init(CardRegistry *registry);
void cards_free(CardRegistry *registry);
bool cards_add(CardRegistry *registry, const char *name);
bool cards_remove(CardRegistry *registry, size_t index);
bool cards_set_authorized(CardRegistry *registry, size_t index, bool authorized);
Card *cards_find(CardRegistry *registry, const char *query);

typedef struct {
    bool     opened;
    uint32_t opened_at;
} Door;

Screen menu_run(Door *door, CardRegistry *cards);
Screen auth_run(CardRegistry *cards);
void card_test_screen(CardRegistry *cards);
