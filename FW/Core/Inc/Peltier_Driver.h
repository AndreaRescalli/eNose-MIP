/*
 * Peltier_Driver.h
 *
 *  Created on: Dec 6, 2024
 *      Author: veget
 */

#ifndef INC_PELTIER_DRIVER_H_
	#define INC_PELTIER_DRIVER_H_

	// =============================================
    //                   INCLUDES
    // =============================================

    #include "main.h"
	#include "Interrupts.h"
	#include "R_driver.h"

	// =============================================
    //                    MACROS
    // =============================================

	#define PELTIER_ON			1

	#define PELTIER_OFF			0

	#define DAC_PELTIER_OFF		1.5

	#define PIN_ENABLE_DRIVER   GPIOB, GPIO_PIN_3

	#define BIAS_PID			1.5

	#define K_P					4

	#define K_I					0.00001

	#define K_D					10

	#define DELTA_T				5

	// =============================================
    //               GLOBALS & FLAGS
    // =============================================

	extern float dac_peltier;

	extern float err_prop;

	extern float err_int;

	extern float err_der;

	extern float err_prop_old;

	extern float err_int_old;

	extern float PID_volt;

	extern uint32_t PID_raw;

	extern DAC_HandleTypeDef hdac1;

	// =============================================
    //                   FUNCTIONS
    // =============================================

	/**
	  * \brief This function enable the peltier cell driver and control it to change power sent to peltier cell.
	  *
	  * \param[in] DAC_PeltierVoltage = voltage to put to the CTLI pi of the driver in order to modify the intensity of heat/cold of the peltier cell.
	 */
	void Peltier_Start(float DAC_PeltierVoltage);


	/**
	  * \brief This function disable the peltier driver and reset the voltage to the level required to not allow current through peltier cell.
	 */
	void Peltier_Init();

#endif /* INC_PELTIER_DRIVER_H_ */
