#include <app.h>
#include <stdio.h>

void ui_clear(void) {
    printf("\033[2J\033[H");
}

void ui_title(const char *title) {
    printf("\n%s\n\n", title);
}

void ui_item(const char *label, bool selected) {
    if (selected) {
        printf(BG BLACK " > %-20s " RESET "\n", label);
    } else {
        printf("   %s\n", label);
    }
}

void ui_flush(void) {
    fflush(stdout);
}
