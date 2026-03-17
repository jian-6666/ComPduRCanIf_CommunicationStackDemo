/**
 * @file App.c
 * @brief Application layer implementation.
 *
 * Drives TX signals (VehicleSpeed, EngineSpeed, EventSignal) and reads
 * RX signals (DoorState, Temperature) exclusively through the COM API.
 * No direct access to PduR or CanIf is permitted.
 */

#include "App.h"
#include "Com.h"
#include "Demo_Log.h"
#include "Com_Cfg.h"

/* -------------------------------------------------------------------------
 * Module-private state
 * ------------------------------------------------------------------------- */

/** @brief Simulated vehicle speed value (km/h), incremented each tick. */
static uint16 App_VehicleSpeed = 0u;

/** @brief Simulated engine speed value (RPM), incremented each tick. */
static uint16 App_EngineSpeed  = 0u;

/** @brief Last read DoorState value — used to detect changes. */
static uint8 App_LastDoorState   = 0xFFu; /* 0xFF = uninitialised sentinel */

/** @brief Last read Temperature value — used to detect changes. */
static uint8 App_LastTemperature = 0xFFu;

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void App_Init(void)
{
    App_VehicleSpeed    = 0u;
    App_EngineSpeed     = 0u;
    App_LastDoorState   = 0xFFu;
    App_LastTemperature = 0xFFu;
}

void App_MainFunction(uint32 currentTick)
{
    uint8 doorState   = 0u;
    uint8 temperature = 0u;

    /* --- Update simulated sensor values --- */
    App_VehicleSpeed = (uint16)((currentTick % 256u) + 60u);  /* 60–315 km/h range */
    App_EngineSpeed  = (uint16)((currentTick % 512u) + 800u); /* 800–1311 RPM range */

    /* --- Write TX signals to COM --- */
    (void)Com_SendSignal(COM_SIGNAL_VEHICLE_SPEED, &App_VehicleSpeed);
    (void)Com_SendSignal(COM_SIGNAL_ENGINE_SPEED,  &App_EngineSpeed);

    /* --- Trigger event TX at tick 50 --- */
    if (currentTick == 50u)
    {
        uint8 eventVal = 0xA5u; /* non-zero event trigger value */
        Demo_Log("APP", "Triggering EventSignal at tick 50");
        (void)Com_SendSignal(COM_SIGNAL_EVENT_SIGNAL, &eventVal);
    }

    /* --- Read RX signals from COM --- */
    (void)Com_ReceiveSignal(COM_SIGNAL_DOOR_STATE,  &doorState);
    (void)Com_ReceiveSignal(COM_SIGNAL_TEMPERATURE, &temperature);

    /* Log only when values change */
    if (doorState != App_LastDoorState)
    {
        App_LastDoorState = doorState;
        Demo_Log("APP", "DoorState updated: %u", (unsigned int)doorState);
    }
    if (temperature != App_LastTemperature)
    {
        App_LastTemperature = temperature;
        Demo_Log("APP", "Temperature updated: %u", (unsigned int)temperature);
    }
}
