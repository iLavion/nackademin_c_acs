#include <app.h>
#include <stdio.h>

Input input_poll(void) {
    InputKey key = input_read_key();

    switch (key.type) {
        case INPUT_KEY_UP:
            return INPUT_UP;
        case INPUT_KEY_DOWN:
            return INPUT_DOWN;
        case INPUT_KEY_LEFT:
            return INPUT_LEFT;
        case INPUT_KEY_RIGHT:
            return INPUT_RIGHT;
        case INPUT_KEY_ENTER:
            return INPUT_SELECT;
        case INPUT_KEY_CHAR:
            switch (key.ch) {
                case 'w':
                case 'W':
                    return INPUT_UP;
                case 's':
                case 'S':
                    return INPUT_DOWN;
                case 'a':
                case 'A':
                    return INPUT_LEFT;
                case 'd':
                case 'D':
                    return INPUT_RIGHT;
                case ' ':
                    return INPUT_SELECT;
                case 'q':
                case 'Q':
                    return INPUT_QUIT;
                default:
                    return INPUT_NONE;
            }
        default:
            return INPUT_NONE;
    }
}

bool input_line(char *buffer, size_t size) {
    size_t len = 0;

    if (size == 0) {
        return false;
    }
    buffer[0] = '\0';

    for (;;) {
        InputKey key = input_read_key();

        switch (key.type) {
            case INPUT_KEY_ENTER:
                putchar('\n');
                fflush(stdout);
                return true;
            case INPUT_KEY_ESCAPE:
                return false;
            case INPUT_KEY_BACKSPACE:
                if (len > 0) {
                    len--;
                    buffer[len] = '\0';
                    fputs("\b \b", stdout);
                    fflush(stdout);
                }
                break;
            case INPUT_KEY_CHAR:
                if (key.ch >= 32 && key.ch < 127 && len + 1 < size) {
                    buffer[len++] = key.ch;
                    buffer[len] = '\0';
                    putchar(key.ch);
                    fflush(stdout);
                }
                break;
            default:
                break;
        }
    }
}
