#include "api-callbacks.h"

#include "api/api-commands.h"
#include "api/api.h"
#include "api-parser/api-parser.h"
#include "clock/clock.h"
#include "weather/weather.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static void version_command(const command_t *command)
{
    puts(command->argc == 0 ? "OK 511-weather-station" : "ERR_ARGS");
}

static void measure_command(const command_t *command)
{
    if (command->argc != 0)
    {
        puts("ERR_ARGS");
        return;
    }

    const weather_sample_t *sample = weather_latest();
    if (sample == NULL)
    {
        puts("ERR_SENSOR");
        return;
    }

    bool negative = sample->temperature_deci_c < 0;
    uint32_t temperature = (uint32_t)sample->temperature_deci_c;
    if (negative)
        temperature = 0u - temperature;
    uint32_t humidity = sample->humidity_deci_pct;
    printf("OK %s%" PRIu32 ".%" PRIu32 " C, %" PRIu32 " mm Hg, %" PRIu32 ".%" PRIu32 " %%RH\n",
           negative ? "-" : "", temperature / 10u, temperature % 10u,
           sample->pressure_mm_hg, humidity / 10u, humidity % 10u);
}

static void time_set_command(const command_t *command)
{
    clock_datetime_t datetime;
    if (!api_parse_datetime(command, &datetime) || !clock_set(&datetime))
    {
        puts("ERR_ARGS");
        return;
    }
    puts("OK");
}

const api_command_t api_commands[] = {
    {"version", "show firmware name", version_command},
    {"measure", "show last temperature, pressure and humidity", measure_command},
    {"time_set", "set date and time YYYY-MM-DD HH:MM:SS", time_set_command},
};

const uint32_t api_command_count = sizeof api_commands / sizeof api_commands[0];

void api_poll(void)
{
    bool invalid_quotes;
    const command_t *command = stdio_text_protocol_handle_quoted(&invalid_quotes);
    if (invalid_quotes)
    {
        puts("ERR_ARGS");
        return;
    }
    if (command == NULL)
        return;

    if (command->truncated || (command->argc != 0 && strcmp(command->name, "help") == 0))
    {
        puts("ERR_ARGS");
        return;
    }
    api_handle(command);
}
