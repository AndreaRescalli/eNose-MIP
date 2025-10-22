/*
 * Peltier_Driver.c
 *
 *  Created on: Dec 6, 2024
 *      Author: veget
 */

// =============================================
//                   INCLUDES
// =============================================

#include "Peltier_Driver.h"


float dac_peltier = DAC_PELTIER_OFF;

// =============================================
//                   GLOBALS
// =============================================

float err_prop_old = 0;

float err_int_old = 0;

float PID_volt = BIAS_PID;

uint32_t PID_raw;


/**
  * \brief This function enable the peltier cell driver and control it to change power sent to peltier cell.
  *
  * \param[in] DAC_PeltierVoltage = voltage to put to the CTLI pi of the driver in order to modify the intensity of heat/cold of the peltier cell.
 */
void Peltier_Start(float DAC_PeltierVoltage){

	// turn on Peltier cells driver (SHDN pin set high)
	HAL_GPIO_WritePin(PIN_ENABLE_DRIVER, PELTIER_ON);

	dac_peltier = DAC_PeltierVoltage * ADC_FS_BIT / ADC_FS_VOLT;
	HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, dac_peltier);
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);

}


/**
  * \brief This function disable the peltier driver and reset the voltage to the level required to not allow current through peltier cell.
 */
void Peltier_Init(){

	// turn off Peltier cells driver (SHDN pin set low)
	HAL_GPIO_WritePin(PIN_ENABLE_DRIVER, PELTIER_OFF);

	dac_peltier = DAC_PELTIER_OFF * ADC_FS_BIT / ADC_FS_VOLT;
	HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, dac_peltier);
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);

}



