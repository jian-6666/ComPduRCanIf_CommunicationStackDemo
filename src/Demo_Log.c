/**
 * @file Demo_Log.c
 * @brief Timestamped logging utility implementation.
 *
 * Outputs lines in the format [TICK XXXX][MODULE] message to stdout.
 * stdout is flushed after each call to ensure real-time visibility.
 */

#include "Demo_Log.h"
#include <stdio.h>
#include <stdarg.h>

/** @brief Current tick value, updated by Demo_SetTick(). */
static uint32 Demo_CurrentTick = 0u;

void Demo_SetTick(uint32 tick)
{
    Demo_CurrentTick = tick;
}

void Demo_Log(const char *module, const char *fmt, ...)
{
    va_list args;

    /* Print the [TICK XXXX][MODULE] prefix — tick zero-padded to 4 digits */
    printf("[TICK %04u][%-5s] ", (unsigned int)Demo_CurrentTick, module);

    /* Print the caller-supplied message */
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    printf("\n");
    fflush(stdout);
}
