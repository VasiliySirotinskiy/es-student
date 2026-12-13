#pragma once

#include <stdbool.h>
#include <stdint.h>

struct bme280;

typedef struct
{
    int32_t temperature_deci_c;
    uint32_t pressure_mm_hg;
    uint32_t humidity_deci_pct;
} weather_sample_t;

void weather_init(struct bme280 *sensor);

// Returns true after an attempted poll, including a failed one.
bool weather_poll(uint64_t now_ms);

// NULL until the first measurement and after a failed poll.
const weather_sample_t *weather_latest(void);
