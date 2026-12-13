#include "weather/weather.h"

#include "bme280-driver.h"

enum { POLL_PERIOD_MS = 1000 };

static bme280_t *sensor;
static uint64_t next_poll_ms;
static weather_sample_t latest;
static bool available;

static weather_sample_t to_weather_sample(const bme280_sample_t *raw)
{
    bool negative = raw->temperature_centi_c < 0;
    uint32_t centi = (uint32_t)raw->temperature_centi_c;
    uint32_t deci = ((negative ? 0u - centi : centi) + 5u) / 10u;

    return (weather_sample_t){
        .temperature_deci_c = negative ? -(int32_t)deci : (int32_t)deci,
        .pressure_mm_hg = (raw->pressure_pa * 1000u + 66661u) / 133322u,
        .humidity_deci_pct = raw->humidity_milli_pct / 100u + (raw->humidity_milli_pct % 100u >= 50u),
    };
}

void weather_init(bme280_t *device)
{
    sensor = device;
    next_poll_ms = 0;
    available = false;
}

bool weather_poll(uint64_t now_ms)
{
    if (now_ms < next_poll_ms)
        return false;

    next_poll_ms = now_ms + POLL_PERIOD_MS;
    if (!available && bme280_init(sensor) != BME280_OK)
        return true;

    bme280_sample_t raw;
    available = bme280_measure(sensor, &raw) == BME280_OK;
    if (available)
        latest = to_weather_sample(&raw);

    return true;
}

const weather_sample_t *weather_latest(void)
{
    return available ? &latest : NULL;
}
