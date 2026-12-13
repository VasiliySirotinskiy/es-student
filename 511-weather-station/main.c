#include "api-callbacks.h"
#include "clock/clock.h"
#include "middleware/middleware.h"
#include "platform/platform.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
#include "ui/ui.h"
#include "weather/weather.h"

static void refresh_screen(const ui_t *ui)
{
    ui_draw_measurements(ui, weather_latest());

    clock_datetime_t datetime;
    if (clock_get(&datetime))
    {
        char date[24], time[12];
        clock_format(&datetime, date, sizeof date, time, sizeof time);
        ui_draw_clock(ui, date, time);
    }
}

int main(void)
{
    pif_t *pif = platform_init();
    middleware_t *middleware = middleware_init(pif);
    const time_pif_t *time = middleware->time;

    stdio_text_protocol_init();
    weather_init(&middleware->sensor);
    clock_init(time);

    ui_t ui;
    bool screen_ready = middleware->display_ready &&
                        ui_init(&ui, &middleware->display, "VasiliySirotinskiy");

    while (1)
    {
        if (weather_poll(time->now_ms(time->context)) && screen_ready)
            refresh_screen(&ui);
        api_poll();
    }
}
