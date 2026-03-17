/**
 * @file App.h
 * @brief Application layer interface.
 *
 * The Application layer drives the demo by writing TX signals to COM and
 * reading RX signals from COM. It does NOT access PduR or CanIf directly.
 */

#ifndef APP_H
#define APP_H

#include "Platform_Types.h"

/**
 * @brief Initialise the Application layer.
 *
 * Resets internal signal values and state.
 */
void App_Init(void);

/**
 * @brief Application periodic main function — call every tick.
 *
 * Updates VehicleSpeed and EngineSpeed each tick and writes them to COM.
 * At tick 50, triggers an event TX by writing EventSignal.
 * Reads DoorState and Temperature from COM and logs any changes.
 *
 * @param currentTick  Current simulation tick value.
 */
void App_MainFunction(uint32 currentTick);

#endif /* APP_H */
