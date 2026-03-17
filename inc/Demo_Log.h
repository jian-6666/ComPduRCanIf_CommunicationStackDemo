/**
 * @file Demo_Log.h
 * @brief Timestamped logging utility for the communication stack demo.
 *
 * Provides a single logging function that outputs lines in the format:
 *   [TICK XXXX][MODULE] message
 * to stdout. All stack layers (App, COM, PduR, CanIf, DET) use this
 * module for trace output.
 */

#ifndef DEMO_LOG_H
#define DEMO_LOG_H

#include "Platform_Types.h"

/**
 * @brief Update the current tick used in log output.
 *
 * Must be called at the start of each tick iteration in the main loop
 * so that all log messages within that tick carry the correct timestamp.
 *
 * @param tick  Current system tick value (0-based).
 */
void Demo_SetTick(uint32 tick);

/**
 * @brief Print a timestamped log message to stdout.
 *
 * Output format: [TICK XXXX][MODULE] message\n
 * The tick counter is zero-padded to four digits.
 * stdout is flushed after each call.
 *
 * @param module  Short module name string (e.g. "COM", "PDUR", "CANIF").
 * @param fmt     printf-style format string.
 * @param ...     Variadic arguments for the format string.
 */
void Demo_Log(const char *module, const char *fmt, ...);

#endif /* DEMO_LOG_H */
