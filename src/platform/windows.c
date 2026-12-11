#include <app.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <rpc.h>
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static HANDLE              console_input = INVALID_HANDLE_VALUE;
static HANDLE              console_output = INVALID_HANDLE_VALUE;
static DWORD               original_output_mode;
static bool                output_mode_saved = false;
static CONSOLE_CURSOR_INFO original_cursor;
static bool                cursor_saved = false;

static HANDLE input_handle(void) {
    if (console_input == INVALID_HANDLE_VALUE || console_input == NULL) {
        console_input = CreateFileW(
            L"CONIN$",
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );
        if (console_input == INVALID_HANDLE_VALUE) {
            console_input = GetStdHandle(STD_INPUT_HANDLE);
        }
    }

    return console_input;
}

void input_init(void) {
    input_handle();

    console_output = GetStdHandle(STD_OUTPUT_HANDLE);

    if (console_output == INVALID_HANDLE_VALUE || console_output == NULL) {
        return;
    }

    if (GetConsoleMode(console_output, &original_output_mode)) {
        DWORD mode = original_output_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        output_mode_saved = SetConsoleMode(console_output, mode) != 0;
    }
}

void input_shutdown(void) {
    if (output_mode_saved) {
        SetConsoleMode(console_output, original_output_mode);
        output_mode_saved = false;
    }
}

uint32_t platform_ticks_ms(void) {
    return (uint32_t)GetTickCount();
}

void platform_cursor_hide(void) {
    HANDLE              output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;

    if (output == INVALID_HANDLE_VALUE || output == NULL) {
        return;
    }

    if (!GetConsoleCursorInfo(output, &info)) {
        return;
    }

    original_cursor = info;
    cursor_saved = true;

    info.bVisible = FALSE;
    SetConsoleCursorInfo(output, &info);
}

void platform_cursor_show(void) {
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    if (!cursor_saved || output == INVALID_HANDLE_VALUE || output == NULL) {
        return;
    }

    SetConsoleCursorInfo(output, &original_cursor);
    cursor_saved = false;
}

void platform_uuid(char out[37]) {
    UUID     uuid;
    RPC_CSTR text = NULL;

    if (UuidCreate(&uuid) != RPC_S_OK || UuidToStringA(&uuid, &text) != RPC_S_OK) {
        out[0] = '\0';
        return;
    }

    for (int i = 0; i < 36; i++) {
        out[i] = (char)tolower((unsigned char)text[i]);
    }
    out[36] = '\0';
    RpcStringFreeA(&text);
}

static bool read_key(KEY_EVENT_RECORD *key) {
    HANDLE       handle = input_handle();
    INPUT_RECORD record;
    DWORD        count = 0;

    for (;;) {
        if (!GetNumberOfConsoleInputEvents(handle, &count) || count == 0) {
            Sleep(100);
            return false;
        }

        if (!ReadConsoleInputW(handle, &record, 1, &count) || count != 1) {
            return false;
        }

        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
            *key = record.Event.KeyEvent;
            return true;
        }
    }
}

InputKey input_read_key(void) {
    InputKey         key = {.type = INPUT_KEY_NONE, .ch = '\0'};
    KEY_EVENT_RECORD event;

    if (!read_key(&event)) {
        return key;
    }

    switch (event.wVirtualKeyCode) {
        case VK_UP:
            key.type = INPUT_KEY_UP;
            return key;
        case VK_DOWN:
            key.type = INPUT_KEY_DOWN;
            return key;
        case VK_LEFT:
            key.type = INPUT_KEY_LEFT;
            return key;
        case VK_RIGHT:
            key.type = INPUT_KEY_RIGHT;
            return key;
        case VK_RETURN:
            key.type = INPUT_KEY_ENTER;
            return key;
        case VK_BACK:
            key.type = INPUT_KEY_BACKSPACE;
            return key;
        case VK_ESCAPE:
            key.type = INPUT_KEY_ESCAPE;
            return key;
        default:
            break;
    }

    WCHAR wc = event.uChar.UnicodeChar;
    if (wc >= 32 && wc < 127) {
        key.type = INPUT_KEY_CHAR;
        key.ch = (char)wc;
    }

    return key;
}
