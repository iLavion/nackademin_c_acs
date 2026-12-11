#define _POSIX_C_SOURCE 200809L

#include <app.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <uuid/uuid.h>

struct InputState {
    struct termios original;
};

uint32_t platform_ticks_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(now.tv_sec * 1000 + now.tv_nsec / 1000000);
}

InputState *input_init(void) {
    InputState *state = malloc(sizeof(*state));
    if (state == NULL) {
        return NULL;
    }

    if (tcgetattr(STDIN_FILENO, &state->original) != 0) {
        free(state);
        return NULL;
    }

    struct termios raw = state->original;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {
        free(state);
        return NULL;
    }

    return state;
}

void input_shutdown(InputState *state) {
    if (state == NULL) {
        return;
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &state->original);
    free(state);
}

void platform_cursor_hide(void) {
    fputs("\033[?25l", stdout);
    fflush(stdout);
}

void platform_cursor_show(void) {
    fputs("\033[?25h", stdout);
    fflush(stdout);
}

void platform_uuid(char out[37]) {
    uuid_t id;
    uuid_generate_random(id);
    uuid_unparse_lower(id, out);
}

void platform_exec_dir(char *out, size_t size) {
    if (size == 0) {
        return;
    }

    ssize_t length = readlink("/proc/self/exe", out, size - 1);

    if (length <= 0) {
        if (getcwd(out, size) == NULL) {
            snprintf(out, size, ".");
        }
        return;
    }

    out[length] = '\0';
    char *slash = strrchr(out, '/');
    if (slash != NULL) {
        *slash = '\0';
    }
}

void platform_make_dir(const char *path) {
    mkdir(path, 0755);
}

InputKey input_read_key(void) {
    InputKey key = {.type = INPUT_KEY_NONE, .ch = '\0'};
    char     ch;

    if (read(STDIN_FILENO, &ch, 1) != 1) {
        return key;
    }

    if (ch == '\033') {
        char sequence;
        if (read(STDIN_FILENO, &sequence, 1) != 1 || sequence != '[') {
            key.type = INPUT_KEY_ESCAPE;
            return key;
        }
        if (read(STDIN_FILENO, &ch, 1) != 1) {
            key.type = INPUT_KEY_ESCAPE;
            return key;
        }
        switch (ch) {
            case 'A':
                key.type = INPUT_KEY_UP;
                break;
            case 'B':
                key.type = INPUT_KEY_DOWN;
                break;
            case 'C':
                key.type = INPUT_KEY_RIGHT;
                break;
            case 'D':
                key.type = INPUT_KEY_LEFT;
                break;
            default:
                break;
        }
        return key;
    }

    if (ch == '\r' || ch == '\n') {
        key.type = INPUT_KEY_ENTER;
    } else if (ch == 127 || ch == 8) {
        key.type = INPUT_KEY_BACKSPACE;
    } else {
        key.type = INPUT_KEY_CHAR;
        key.ch = ch;
    }

    return key;
}
