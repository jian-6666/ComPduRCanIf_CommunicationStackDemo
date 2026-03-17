/**
 * @file Demo_Config.h
 * @brief Extern declarations for the static configuration objects.
 *
 * Include this header in main.c and test files to access the pre-built
 * configuration tables defined in Demo_Config.c.
 */

#ifndef DEMO_CONFIG_H
#define DEMO_CONFIG_H

#include "Com.h"
#include "PduR.h"

/** @brief Top-level COM configuration — pass to Com_Init(). */
extern const Com_ConfigType  Com_Config;

/** @brief Top-level PduR configuration — pass to PduR_Init(). */
extern const PduR_ConfigType PduR_Config;

#endif /* DEMO_CONFIG_H */
