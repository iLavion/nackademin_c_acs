#include <door.h>
#include <platform.h>
#include <stdbool.h>
#include <stdint.h>

static bool     opened = false;
static uint32_t opened_at = 0;

void door_open(void) {
    opened = true;
    opened_at = platform_ticks_ms();
}

void door_update(void) {
    if (opened && platform_ticks_ms() - opened_at >= DOOR_OPEN_MS) {
        opened = false;
    }
}

bool door_is_open(void) {
    return opened;
}

uint32_t door_remaining_ms(void) {
    if (!opened) {
        return 0;
    }

    uint32_t elapsed = platform_ticks_ms() - opened_at;
    return elapsed >= DOOR_OPEN_MS ? 0 : DOOR_OPEN_MS - elapsed;
}
