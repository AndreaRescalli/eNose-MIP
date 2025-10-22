/*
 * Utils.h
 *
 *  Created on: Jan 8, 2025
 *      Author: veget
 */

#ifndef INC_UTILS_H_
	#define INC_UTILS_H_

	// =============================================
    //                   INCLUDES
    // =============================================
	#include "main.h"
	#include "BME280.h"
    #include <stdio.h>

	// =============================================
    //                   GLOBALS
    // =============================================

	extern uint32_t integer_part;

	extern uint16_t decimal_part;


	/*
	*   \brief Retrieve temperature, pressure and humidity values from both BME280 sensors.
	*
	*   This function is used to retrieve the values from the bme280's data and then they are used to compute the mean value.
	*
	*   \param[in] data_bme : Pointer to bme280 data struct
	*/
	void BME_Data(BME280* data_bme);

	/*
    *   \brief Prepare Global data buffer.
    *
    *   This function creates a data buffer containing the gas
    *   sensors voltage (in digit) and bme280's data.
    *
    *   \param[in] gas_sens : Pointer to the gas_sensor struct
    *   \param[in] data_bme : Pointer to bme280 data struct
    */
    void BundleData(uint32_t mean_temp, uint32_t mean_press, uint32_t mean_hum,
					uint32_t R_ref_S1, uint32_t R_ref_S2, uint32_t R_sense_S1,
					uint32_t R_sense_S2, uint32_t PID_volt);

#endif /* INC_UTILS_H_ */
