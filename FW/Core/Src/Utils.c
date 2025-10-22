/*
 * Utils.c
 *
 *  Created on: Jan 8, 2025
 *      Author: veget
 */

#include "Utils.h"
#include "string.h"

uint32_t integer_part = 0;
uint16_t decimal_part = 0;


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
				uint32_t R_sense_S2, uint32_t PID_raw){

	// Data bundle

	integer_part = (uint32_t)(R_ref_S1);
	decimal_part = ((uint16_t)(0*1000))%1000;

	GlobalBuffer[1] = (uint8_t) (integer_part >> 24);
	GlobalBuffer[2] = (uint8_t) (integer_part >> 16);
	GlobalBuffer[3] = (uint8_t) (integer_part >> 8);
	GlobalBuffer[4] = (uint8_t) (integer_part & 0xFF);
	GlobalBuffer[5] = (uint8_t) (decimal_part >> 8);
	GlobalBuffer[6] = (uint8_t) (decimal_part & 0xFF);

	integer_part = (uint32_t)(R_sense_S1);
	decimal_part = ((uint16_t)(R_sense_S1*1000))%1000;

	GlobalBuffer[7]  = (uint8_t) (integer_part >> 24);
	GlobalBuffer[8]  = (uint8_t) (integer_part >> 16);
	GlobalBuffer[9] = (uint8_t) (integer_part >> 8);
	GlobalBuffer[10] = (uint8_t) (integer_part & 0xFF);
	GlobalBuffer[11] = (uint8_t) (decimal_part >> 8);
	GlobalBuffer[12] = (uint8_t) (decimal_part & 0xFF);

	integer_part = (uint32_t)(R_ref_S2);
	decimal_part = ((uint16_t)(0*1000))%1000;

	GlobalBuffer[13] = (uint8_t) (integer_part >> 24);
	GlobalBuffer[14] = (uint8_t) (integer_part >> 16);
	GlobalBuffer[15] = (uint8_t) (integer_part >> 8);
	GlobalBuffer[16] = (uint8_t) (integer_part & 0xFF);
	GlobalBuffer[17] = (uint8_t) (decimal_part >> 8);
	GlobalBuffer[18] = (uint8_t) (decimal_part & 0xFF);

	integer_part = (uint32_t)(R_sense_S2);
	decimal_part = ((uint16_t)(R_sense_S1*1000))%1000;

	GlobalBuffer[19] = (uint8_t) (integer_part >> 24);
	GlobalBuffer[20] = (uint8_t) (integer_part >> 16);
	GlobalBuffer[21] = (uint8_t) (integer_part >> 8);
	GlobalBuffer[22] = (uint8_t) (integer_part & 0xFF);
	GlobalBuffer[23] = (uint8_t) (decimal_part >> 8);
	GlobalBuffer[24] = (uint8_t) (decimal_part & 0xFF);

	// BME280 bundle data
	// Press
	GlobalBuffer[25] = ((uint8_t) (mean_press >> 24) & 0xFF);
	GlobalBuffer[26] = ((uint8_t) (mean_press >> 16) & 0xFF);
	GlobalBuffer[27] = ((uint8_t) (mean_press >> 8) & 0xFF);
	GlobalBuffer[28] = ((uint8_t) (mean_press) & 0xFF);
	// Temperature
	GlobalBuffer[29] = ((uint8_t) (mean_temp >> 24) & 0xFF);
	GlobalBuffer[30] = ((uint8_t) (mean_temp >> 16) & 0xFF);
	GlobalBuffer[31] = ((uint8_t) (mean_temp >> 8) & 0xFF);
	GlobalBuffer[32] = ((uint8_t) (mean_temp) & 0xFF);
	// Humidity
	GlobalBuffer[33] = ((uint8_t) (mean_hum >> 24) & 0xFF);
	GlobalBuffer[34] = ((uint8_t) (mean_hum >> 16) & 0xFF);
	GlobalBuffer[35] = ((uint8_t) (mean_hum >> 8) & 0xFF);
	GlobalBuffer[36] = ((uint8_t) (mean_hum) & 0xFF);
	// PID Voltage
	GlobalBuffer[37] = ((uint8_t) (PID_raw >> 24) & 0xFF);
	GlobalBuffer[38] = ((uint8_t) (PID_raw >> 16) & 0xFF);
	GlobalBuffer[39] = ((uint8_t) (PID_raw >> 8) & 0xFF);
	GlobalBuffer[40] = ((uint8_t) (PID_raw) & 0xFF);

} // end BundleData


void BME_Data(BME280* data_bme) {

    // Get pointer to struct to Gas sensor voltage and BME data.
    BME280_Data *bme280 = &data_bme->data;

    // BME280 bundle data
    // Press
    GlobalBuffer[25] = ((uint8_t) (bme280->pressure >> 24) & 0xFF);
    GlobalBuffer[26] = ((uint8_t) (bme280->pressure >> 16) & 0xFF);
    GlobalBuffer[27] = ((uint8_t) (bme280->pressure >> 8) & 0xFF);
    GlobalBuffer[28] = ((uint8_t) (bme280->pressure) & 0xFF);
    // Temperature
    GlobalBuffer[29] = ((uint8_t) (bme280->temperature >> 24) & 0xFF);
    GlobalBuffer[30] = ((uint8_t) (bme280->temperature >> 16) & 0xFF);
    GlobalBuffer[31] = ((uint8_t) (bme280->temperature >> 8) & 0xFF);
    GlobalBuffer[32] = ((uint8_t) (bme280->temperature) & 0xFF);
    // Humidity
    GlobalBuffer[33] = ((uint8_t) (bme280->humidity >> 24) & 0xFF);
    GlobalBuffer[34] = ((uint8_t) (bme280->humidity >> 16) & 0xFF);
    GlobalBuffer[35] = ((uint8_t) (bme280->humidity >> 8) & 0xFF);
    GlobalBuffer[36] = ((uint8_t) (bme280->humidity) & 0xFF);

} // end BME_Data
