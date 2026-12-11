#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdlib.h"

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t line_length = 0;
static bool overflow = false;
static command_t command;

void stdio_text_protocol_init(void)
{
    line[0] = '\0';
    line_length = 0;
    overflow = false;
    command = (command_t){0};
}

const char *stdio_text_protocol_handle_line(bool *truncated)
{
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        if (line_length == 0)
        {
            return NULL;
        }

        putchar('\n');
        line[line_length] = '\0';
        *truncated = overflow;
        line_length = 0;
        overflow = false;
        return line;
    }

    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (line_length > 0)
        {
            line[--line_length] = '\0';
            overflow = false;
            printf("\b \b");
        }

        return NULL;
    }

    if (symbol >= 0x20 && symbol <= 0x7e)
    {
        if (line_length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
        {
            line[line_length++] = (char)symbol;
            putchar(symbol);
        }
        else
        {
            overflow = true;
        }
    }

    return NULL;
}

static const command_t *read_command(bool keep_tail)
{
    bool truncated;
    if (stdio_text_protocol_handle_line(&truncated) == NULL)
    {
        return NULL;
    }

    command = (command_t){.truncated = truncated};
    char *cursor = line;
    while (*cursor != '\0')
    {
        if (*cursor == ' ')
        {
            ++cursor;
            continue;
        }

        if (command.name == NULL)
        {
            command.name = cursor;
        }
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.argv[command.argc++] = cursor;
        }
        else
        {
            command.truncated = true;
            break;
        }

        while (*cursor != '\0' && *cursor != ' ')
        {
            ++cursor;
        }

        if (*cursor == ' ')
        {
            *cursor++ = '\0';
            if (keep_tail && command.argc == STDIO_TEXT_PROTOCOL_MAX_ARGS)
            {
                command.tail = cursor;
                break;
            }
        }
    }

    return command.name != NULL ? &command : NULL;
}

const command_t *stdio_text_protocol_handle(void)
{
    return read_command(false);
}

const command_t *stdio_text_protocol_handle_with_tail(void)
{
    return read_command(true);
}
