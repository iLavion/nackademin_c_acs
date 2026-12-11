#include <app.h>
#include <stdio.h>

int main(void) {
    InputState *input = input_init();
    if (input == NULL) {
        fprintf(stderr, "Failed to initialize terminal input.\n");
        return 1;
    }

    platform_cursor_hide();

    CardRegistry cards;
    if (!cards_init(&cards)) {
        fprintf(stderr, "Failed to initialize the card registry.\n");
        platform_cursor_show();
        input_shutdown(input);
        return 1;
    }

    Door door = {0};

    Screen screen = SCREEN_MENU;
    while (screen != SCREEN_DONE) {
        switch (screen) {
            case SCREEN_MENU:
                screen = menu_run(&door, &cards);
                break;
            case SCREEN_AUTH:
                screen = auth_run(&cards);
                break;
            case SCREEN_DONE:
                break;
        }
    }

    printf("\033[2J\033[H");
    platform_cursor_show();
    cards_free(&cards);
    input_shutdown(input);
    return 0;
}
