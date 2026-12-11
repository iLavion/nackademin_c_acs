#pragma once

#include <stdbool.h>
#include <stdint.h>

#define DOOR_OPEN_MS 3000u

void door_open(void);
void door_update(void);
bool door_is_open(void);
uint32_t door_remaining_ms(void);
