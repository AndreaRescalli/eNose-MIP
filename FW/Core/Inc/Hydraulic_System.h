/*
 * Hydraulic_System.h
 *
 *  Created on: Dec 19, 2024
 *      Author: veget
 */

#ifndef INC_HYDRAULIC_SYSTEM_H_
	#define INC_HYDRAULIC_SYSTEM_H_

	// =============================================
    //                   INCLUDES
    // =============================================

    #include "main.h"
	#include "Interrupts.h"

	// =============================================
    //                    MACROS
    // =============================================

	#define STATE_ON			1

	#define STATE_OFF			0

	#define PUMP_IN   		GPIOA, GPIO_PIN_12

	#define PUMP_OUT   		GPIOB, GPIO_PIN_4

	#define VALVE_IN  		GPIOC, GPIO_PIN_14

	#define VALVE_OUT   	GPIOC, GPIO_PIN_15

	// =============================================
    //                   FUNCTIONS
    // =============================================

	/**
	  * \brief Pump IN activation/disactivation.
	  */
	void PumpIN(uint8_t state);


	/**
	  * \brief Pump OUT activation/disactivation.
	  */
	void PumpOUT(uint8_t state);


	/**
	  * \brief Valve IN activation/disactivation.
	  */
	void ValveIN(uint8_t state);


	/**
	  * \brief Valve OUT activation/disactivation.
	  */
	void ValveOUT(uint8_t state);


#endif /* INC_HYDRAULIC_SYSTEM_H_ */
