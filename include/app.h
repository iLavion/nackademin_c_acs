#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RESET "\033[0m"
#define BG "\033[47m"
#define BLACK "\033[30m"

typedef enum {
    SCREEN_MENU,
    SCREEN_AUTH,
    SCREEN_DONE,
} Screen;

typedef struct {
    Screen (*run)(void);
} ScreenHandler;

extern ScreenHandler menu;
extern ScreenHandler auth;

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

void input_init(void);
void input_shutdown(void);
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

void card_test_screen(void);
void cards_init(void);
