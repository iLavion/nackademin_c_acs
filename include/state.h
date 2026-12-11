#pragma once

#include <stdbool.h>

#define RESET "\033[0m"
#define BG "\033[47m"
#define BLACK "\033[30m"

typedef enum {
    SCREEN_MENU,
    SCREEN_DONE,
} Screen;

typedef struct {
    Screen (*run)(void);
} ScreenHandler;

extern ScreenHandler menu;

typedef Screen (*MenuAction)(void);

typedef struct {
    const char *label;
    MenuAction  action;
} MenuItem;

typedef struct {
    int  number;
    bool has_access;
    char added_at[11];
} Card;
