/*
 * Hydraulic_System.c
 *
 *  Created on: Dec 19, 2024
 *      Author: veget
 */

// =============================================
//                   INCLUDES
// =============================================

#include "Interrupts.h"
#include "Hydraulic_System.h"


/**
  * \brief Pump IN activation/disactivation.
  */
void PumpIN(uint8_t state){
	HAL_GPIO_WritePin(PUMP_IN, state);
}


/**
  * \brief Pump OUT activation/disactivation.
  */
void PumpOUT(uint8_t state){
	HAL_GPIO_WritePin(PUMP_OUT, state);
}


/**
  * \brief Valve IN activation/disactivation.
  */
void ValveIN(uint8_t state){
	HAL_GPIO_WritePin(VALVE_IN, state);
}


/**
  * \brief Valve OUT activation/disactivation.
  */
void ValveOUT(uint8_t state){
	HAL_GPIO_WritePin(VALVE_OUT, state);
}

