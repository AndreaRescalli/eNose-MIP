/*
 * BME280.c
 *
 *  Created on: Dec 6, 2024
 *      Author: veget
 */


// =============================================
//                   INCLUDES
// =============================================

#include "BME280.h"
#include "BME280_I2C_Interface.h"
#include "BME280_RegMap.h"

uint32_t temp1 = 0;

uint32_t temp2 = 0;

uint8_t flag_temp1 = 0;

uint8_t flag_temp2 = 0;

uint8_t flag_alarm_temp = 0;

BME280_ErrorCode error;

//FLASH_EraseInitTypeDef EraseInitStruct;

//uint32_t PageError = 0;

uint8_t H_OSR = BME280_OVERSAMPLING_1X;

uint8_t T_OSR = BME280_OVERSAMPLING_2X;

uint8_t P_OSR = BME280_OVERSAMPLING_1X;

uint8_t SB_TIME = BME280_TSTANBDY_0_5_MS;

uint8_t FILT = BME280_FILTER_COEFF_16;

/******************************************/
/*          Function Definitions          */
/******************************************/

BME280_ErrorCode BME280_Start(BME280* bme280)
{
    uint8_t try_counts = 5;
    BME280_ErrorCode error;
    uint8_t who_am_i_value = 0x00;
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Start I2C Interface
    BME280_I2C_Interface_Start();
    // Check null pointer
    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK)
    {
        while(try_counts)
        {
            // Check device presence on I2C bus
            error = BME280_ReadWhoAmI(&who_am_i_value, BME280_I2C_ADDRESS);
            if (error == BME280_OK && who_am_i_value == BME280_WHO_AM_I)
            {
                bme280->chip_id = BME280_WHO_AM_I;
                error = BME280_Reset(bme280);
                if (error == BME280_OK)
                {
                    // Read calibration data
                    error = BME280_ReadCalibrationData(bme280);
                }
                break;
            }

            HAL_Delay(1);
            --try_counts;
        }

        if (!try_counts)
        {
            error = BME280_E_DEV_NOT_FOUND;
        }
    }
    else
    {
        error = BME280_E_NULL_PTR;
    }
    return error;
}

BME280_ErrorCode BME280_ReadWhoAmI(uint8_t* who_am_i, uint8_t device_address)
{
    // Read WHO AM I register
	BME280_ErrorCode error = BME280_I2C_Interface_ReadRegister(device_address,
                                        BME280_WHO_AM_I_REG_ADDR, who_am_i);

	return error;
}

BME280_ErrorCode BME280_Reset(BME280* bme280)
{
    BME280_ErrorCode error; // Error code returned by function
    uint8_t try_counts = 5; // Number of trials before returning
    uint8_t status_reg = 0; // Status register value
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Check for null pointer
    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK)
    {
        // Write reset value to sensor reset register
        error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS,
                            BME280_RESET_REG_ADDR, BME280_RESET_COMMAND);
        if (error == BME280_OK)
        {
            // If NVM not copied yet, wait for NVM to copy --> Status register
            do
            {
                HAL_Delay(2);
                error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
                    BME280_STATUS_REG_ADDR, &status_reg);
            } while ((error == BME280_OK) && (try_counts--) && (status_reg & BME280_STATUS_IM_UPDATE));

            if (status_reg & BME280_STATUS_IM_UPDATE)
            {
                error = BME280_E_NVM_COPY_FAILED;
            }
            else
            {
                // Restore settings
                BME280_SetHumidityOversampling(bme280, bme280->settings.osr_h);
                BME280_SetTemperatureOversampling(bme280, bme280->settings.osr_t);
                BME280_SetPressureOversampling(bme280, bme280->settings.osr_p);
                BME280_SetIIRFilter(bme280, bme280->settings.filter);
                BME280_SetStandbyTime(bme280, bme280->settings.stanby_time);
                BME280_SetMode(bme280, bme280->settings.mode);
            }
        }
    }
    else
    {
        error = BME280_E_NULL_PTR;
    }
    return error;
}

BME280_ErrorCode BME280_ReadStatusRegister(uint8_t* value, BME280* bme280)
{
	uint8_t BME280_I2C_ADDRESS = bme280->address;

    BME280_ErrorCode error;
    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
        BME280_STATUS_REG_ADDR, value);
    return error;
}

BME280_ErrorCode BME280_GetSensorMode(BME280* bme280)
{
	uint8_t BME280_I2C_ADDRESS = bme280->address;

    BME280_ErrorCode error;
    error = BME280_NullPtrCheck(bme280);
    if ( error == BME280_OK)
    {
        uint8_t reg_data;
        error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
            BME280_CTRL_MEAS_REG_ADDR,
            &reg_data);
        if ( error == BME280_OK)
        {
            bme280->settings.mode = reg_data & 0x03;
        }
    }
    return error;
}

BME280_ErrorCode BME280_SetHumidityOversampling(BME280* bme280, BME280_Oversampling hos) {

    BME280_ErrorCode error;
    uint8_t reg_data = 0x00;
	uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Read current register value
    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK) {

        // Check if device is in sleep mode
        error = BME280_GetSensorMode(bme280);
        if (error == BME280_OK && bme280->settings.mode != BME280_SLEEP_MODE) {
            error = BME280_SetSleepMode(bme280);
        }

        if (error == BME280_OK) {

            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
                BME280_CTRL_HUM_REG_ADDR, &reg_data);
            if (error == BME280_OK) {

                // Set new value of register
                reg_data &= ~0x07;
                reg_data |= hos;

                // Write new value to ctrl hum register
                error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS, BME280_CTRL_HUM_REG_ADDR, reg_data);
                if (error == BME280_OK) {

                    // Read value of control meas register -> R&W the ctrl meas reg to make hum changes effective
                    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CTRL_MEAS_REG_ADDR, &reg_data);
                    if (error == BME280_OK) {

                        // Write value of control meas register
                        error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS, BME280_CTRL_MEAS_REG_ADDR, reg_data);
                        if (error == BME280_OK) {

                            // Read what we've written on register to be sure
                            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CTRL_HUM_REG_ADDR, &reg_data);
                            if (error == BME280_OK) {
                                // Save the actual value written on register
                                reg_data &= 0x07;
                                bme280->settings.osr_h = reg_data;
                            }
                        }
                    }
                }
            }
        }
    }
    return error;
}


BME280_ErrorCode BME280_SetTemperatureOversampling(BME280* bme280, BME280_Oversampling tos) {

    BME280_ErrorCode error;
    uint8_t reg_data = 0x00;
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Read current register value
    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK) {

        error = BME280_GetSensorMode(bme280);
        if (error == BME280_OK && bme280->settings.mode != BME280_SLEEP_MODE) {
            error = BME280_SetSleepMode(bme280);
        }

        if (error == BME280_OK) {

            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
                    BME280_CTRL_MEAS_REG_ADDR, &reg_data);
            if (error == BME280_OK) {

                // Set new value of register
                reg_data &= ~0xE0; // Clear bits 7,6,5
                reg_data |= (tos << 5);

                // Write new value to ctrl meas register
                error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS,
                                    BME280_CTRL_MEAS_REG_ADDR, reg_data);
                if (error == BME280_OK) {

                    // Read what we've written on register to be sure
                    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CTRL_MEAS_REG_ADDR, &reg_data);
                    if (error == BME280_OK) {
                        // Save the actual value written on register
                        reg_data &= 0xE0; // Take bits 7,6,5
                        bme280->settings.osr_t = reg_data>>5;
                    }
                }
            }
        }
    }
    return error;
}


BME280_ErrorCode BME280_SetPressureOversampling(BME280* bme280, BME280_Oversampling pos) {

    BME280_ErrorCode error;
    uint8_t reg_data = 0x00;
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Read current register value
    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK) {

        error = BME280_GetSensorMode(bme280);
        if (error == BME280_OK && bme280->settings.mode != BME280_SLEEP_MODE) {
            error = BME280_SetSleepMode(bme280);
        }

        if (error == BME280_OK) {

            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
                    BME280_CTRL_MEAS_REG_ADDR, &reg_data);
            if (error == BME280_OK) {

                // Set new value of register
                reg_data &= ~0x1C;    // Clear bits 4,3,2
                reg_data |= (pos << 2);

                // Write new value to ctrl meas register
                error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS,
                                    BME280_CTRL_MEAS_REG_ADDR, reg_data);
                if (error == BME280_OK) {

                    // Read what we've written on register to be sure
                    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CTRL_MEAS_REG_ADDR, &reg_data);
                    if (error == BME280_OK) {
                        // Save the actual value written on register
                        reg_data &= 0x1C; // Take bits 4,3,2
                        bme280->settings.osr_p = reg_data>>2;
                    }
                }
            }
        }
    }
    return error;
}


BME280_ErrorCode BME280_SetMode(BME280* bme280, uint8_t mode)
{
    BME280_ErrorCode error;
    uint8_t reg_data = 0x00;
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    error = BME280_NullPtrCheck(bme280);
    if (error == BME280_OK)
    {
        // Read current register value
        error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
            BME280_CTRL_MEAS_REG_ADDR, &reg_data);
        if (error == BME280_OK)
        {
            // Set new value of register
            reg_data &= ~0x03; // Bit 1,0
            reg_data |= mode;
            // Write new value to ctrl meas register
            error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS, BME280_CTRL_MEAS_REG_ADDR, reg_data);
            if ( error == BME280_OK)
            {
                bme280->settings.mode = mode;
            }
        }
    }
    return error;
}

BME280_ErrorCode BME280_SetSleepMode(BME280* bme280)
{
    // Set sleep mode
    return BME280_SetMode(bme280, BME280_SLEEP_MODE);
}

BME280_ErrorCode BME280_SetForcedMode(BME280* bme280)
{
    // Set forced mode
   return BME280_SetMode(bme280, BME280_FORCED_MODE);
}

BME280_ErrorCode BME280_SetNormalMode(BME280* bme280)
{
    // Set normal mode
   return BME280_SetMode(bme280, BME280_NORMAL_MODE);
}


BME280_ErrorCode BME280_SetStandbyTime(BME280* bme280, BME280_TStandby tStandby) {

    BME280_ErrorCode error;
    error = BME280_NullPtrCheck(bme280);
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    if (error == BME280_OK) {

        error = BME280_GetSensorMode(bme280);
        if (error == BME280_OK && bme280->settings.mode != BME280_SLEEP_MODE) {
            error = BME280_SetSleepMode(bme280);
        }
        if (error == BME280_OK) {

            // Read current register value
            uint8_t reg_data = 0x00;
            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, &reg_data);
            if (error == BME280_OK) {

                // Set new value of register
                reg_data &= ~0xE0;    // Clear bits 7,6,5
                reg_data |= (tStandby << 5);

                // Write new value to config register
                error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, reg_data);
                if (error == BME280_OK) {

                    // Read what we've written on register to be sure
                    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, &reg_data);
                    if (error == BME280_OK) {
                        // Save the actual value written on register
                        reg_data &= 0xE0; // Take bits 7,6,5
                        bme280->settings.stanby_time = reg_data>>5;
                    }
                }
            }
        }
    }
    return error;
}


BME280_ErrorCode BME280_SetIIRFilter(BME280* bme280, BME280_Filter filter) {

    BME280_ErrorCode error;
    error = BME280_NullPtrCheck(bme280);
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    if (error == BME280_OK) {

        error = BME280_GetSensorMode(bme280);
        if (error == BME280_OK && bme280->settings.mode != BME280_SLEEP_MODE) {
            error = BME280_SetSleepMode(bme280);
        }
        if (error == BME280_OK) {

            // Read current register value
            uint8_t reg_data = 0x00;
            error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, &reg_data);
            if (error == BME280_OK) {

                // Set new value of register
                reg_data &= ~0x1C;    // Clear bits 4,3,2
                reg_data |= (filter << 2);

                // Write new value to config register
                error = BME280_I2C_Interface_WriteRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, reg_data);
                if (error == BME280_OK) {

                    // Read what we've written on register to be sure
                    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS, BME280_CONFIG_REG_ADDR, &reg_data);
                    if (error == BME280_OK) {
                        // Save the actual value written on register
                        reg_data &= 0x1C; // Take bits 4,3,2
                        bme280->settings.filter = reg_data>>2;
                    }
                }
            }
        }
    }
    return error;
}

BME280_ErrorCode BME280_ReadCalibrationData(BME280* bme280)
{
    // Error code returned by the function
    BME280_ErrorCode error;
    // Array where we will store calibration data
    uint8_t calib_data[BME280_TEMP_PRESS_CALIB_DATA_LEN] = {0};
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    // Read calibration data
    error = BME280_I2C_Interface_ReadRegisterMulti(BME280_I2C_ADDRESS,
                BME280_CALIB_TEMP_PRESS_REG_ADDR,
                calib_data,
				sizeof(calib_data));
    if (error == BME280_OK)
    {
        // Parse calibration data
        BME280_ParseTempPressCalibData(bme280, calib_data);
        // Read humidity calibration data
        error = BME280_I2C_Interface_ReadRegisterMulti(BME280_I2C_ADDRESS,
                BME280_CALIB_HUM_REG_ADDR,
                calib_data,
				sizeof(calib_data));
        if (error == BME280_OK)
        {
            BME280_ParseHumidityCalibData(bme280, calib_data);
        }
    }
    return error;

}

BME280_ErrorCode BME280_ReadData(BME280* bme280, uint8_t sensor_comp)
{
    BME280_ErrorCode error;
    uint8_t status_reg = 0;
    uint8_t reg_data[BME280_P_T_H_DATA_LEN] = {0};
    uint8_t BME280_I2C_ADDRESS = bme280->address;

    error = BME280_ReadStatusRegister(&status_reg, bme280);
    if(error == BME280_OK && ((status_reg & 8) == 0)) {

        error = BME280_NullPtrCheck(bme280);
        if ( error == BME280_OK)
        {
            error = BME280_I2C_Interface_ReadRegisterMulti(BME280_I2C_ADDRESS,
                            BME280_PRESS_MSB_REG_ADDR,
                            reg_data,
							sizeof(reg_data));
            if ( error == BME280_OK)
            {
                // Parse sensor data
                BME280_ParseSensorData(bme280, reg_data);

                // Compensate sensor data
                error = BME280_CompensateData(bme280, sensor_comp);
            }
        }
        else
        {
            error = BME280_E_NULL_PTR;
        }
    }

    return error;
}

void BME280_ParseTempPressCalibData(BME280* bme280, uint8_t* reg_data)
{
    // Get pointer to struct to calibration data
    BME280_Calib_Data *calib_data = &bme280->calib_data;
    // Parse temperature and pressure calibration data
    calib_data->dig_T1 = BME280_CONCAT_BYTES(reg_data[1],reg_data[0]);
    calib_data->dig_T2 = (int16_t)BME280_CONCAT_BYTES(reg_data[3],reg_data[2]);
    calib_data->dig_T3 = (int16_t)BME280_CONCAT_BYTES(reg_data[5],reg_data[4]);
    calib_data->dig_P1 = BME280_CONCAT_BYTES(reg_data[7],reg_data[6]);
    calib_data->dig_P2 = (int16_t)BME280_CONCAT_BYTES(reg_data[9], reg_data[8]);
    calib_data->dig_P3 = (int16_t)BME280_CONCAT_BYTES(reg_data[11], reg_data[10]);
    calib_data->dig_P4 = (int16_t)BME280_CONCAT_BYTES(reg_data[13], reg_data[12]);
    calib_data->dig_P5 = (int16_t)BME280_CONCAT_BYTES(reg_data[15], reg_data[14]);
    calib_data->dig_P6 = (int16_t)BME280_CONCAT_BYTES(reg_data[17], reg_data[16]);
    calib_data->dig_P7 = (int16_t)BME280_CONCAT_BYTES(reg_data[19], reg_data[18]);
    calib_data->dig_P8 = (int16_t)BME280_CONCAT_BYTES(reg_data[21], reg_data[20]);
    calib_data->dig_P9 = (int16_t)BME280_CONCAT_BYTES(reg_data[23], reg_data[22]);
    calib_data->dig_H1 = reg_data[25];
}

void BME280_ParseHumidityCalibData(BME280* bme280, uint8_t* reg_data)
{
    // Get pointer to struct with calibration data
    BME280_Calib_Data* calib_data = &bme280->calib_data;
    // Parse temperature and pressure calibration data
    int16_t dig_H4_lsb;
    int16_t dig_H4_msb;
    int16_t dig_H5_lsb;
    int16_t dig_H5_msb;

    calib_data->dig_H2 = (int16_t)BME280_CONCAT_BYTES(reg_data[1], reg_data[0]);
    calib_data->dig_H3 = reg_data[2];
    dig_H4_msb = (int16_t)(int8_t)reg_data[3] * 16;
    dig_H4_lsb = (int16_t)(reg_data[4] & 0x0F);
    calib_data->dig_H4 = dig_H4_msb | dig_H4_lsb;
    dig_H5_msb = (int16_t)(int8_t)reg_data[5] * 16;
    dig_H5_lsb = (int16_t)(reg_data[4] >> 4);
    calib_data->dig_H5 = dig_H5_msb | dig_H5_lsb;
    calib_data->dig_H6 = (int8_t)reg_data[6];
}

void BME280_ParseSensorData(BME280* bme280, uint8_t* reg_data)
{
    // Pointer to uncompensated data
    BME280_Uncomp_Data* uncomp_data = &bme280->uncomp_data;
    // Variables to store data
    uint32_t data_xlsb;
    uint32_t data_lsb;
    uint32_t data_msb;

    // Pressure
    data_msb = (uint32_t) reg_data[0] << 12;
    data_lsb = (uint32_t) reg_data[1] << 4;
    data_xlsb = (uint32_t) reg_data[2] >> 4;
    uncomp_data->pressure = data_msb | data_lsb | data_xlsb;

    // Temperature
    data_msb = (uint32_t) reg_data[3] << 12;
    data_lsb = (uint32_t) reg_data[4] << 4;
    data_xlsb = (uint32_t) reg_data[5] >> 4;
    uncomp_data->temperature = data_msb | data_lsb | data_xlsb;

    // Humidity
    data_msb = (uint32_t) reg_data[6] << 8;
    data_lsb = (uint32_t) reg_data[7];
    uncomp_data->humidity = data_msb | data_lsb;
}

BME280_ErrorCode BME280_CompensateData(BME280* bme280, uint8_t sensor_comp)
{
    BME280_ErrorCode error = BME280_OK;
    // Set up data with initialization to 0
    BME280_Data* data = &bme280->data;
    data->temperature = 0;
    data->pressure = 0;
    data->humidity = 0;

    // If we need to compensate temperature, pressure, or humidity
    if ( sensor_comp & ( BME280_TEMP_COMP | BME280_PRESS_COMP | BME280_HUM_COMP ))
    {
        // Compensate temperature data
        data->temperature = BME280_CompensateTemperature(bme280);
    }
    if (sensor_comp & BME280_PRESS_COMP)
    {

        // Compensate pressure data
        data->pressure = BME280_CompensatePressure(bme280);
    }
    if (sensor_comp & BME280_HUM_COMP)
    {
        // Compensate humidity data
        data->humidity = BME280_CompensateHumidity(bme280);
    }

    return error;
}

int32_t BME280_CompensateTemperature(BME280* bme280)
{
    // Set up variables
    int32_t var1;
    int32_t var2;
    int32_t temperature;
    int32_t temperature_min = -4000;
    int32_t temperature_max = 8500;

    // Get pointer to uncompensated data structure
    BME280_Uncomp_Data* uncomp_data = &bme280->uncomp_data;
    // Get pointer to calibration data
    BME280_Calib_Data* calib_data = &bme280->calib_data;

    var1 = (int32_t)((uncomp_data->temperature/8) - ((int32_t)calib_data->dig_T1 * 2));
    var1 = (var1*((int32_t)calib_data->dig_T2))/2048;
    var2 = (int32_t)((uncomp_data->temperature / 16) - ((int32_t)calib_data->dig_T1));
    var2 = (((var2*var2)/4096) * ((int32_t)calib_data->dig_T3))/16384;
    calib_data->t_fine = var1 + var2;
    temperature = (calib_data->t_fine * 5 + 128 ) / 256;
    if (temperature < temperature_min)
        temperature = temperature_min;
    if (temperature > temperature_max)
        temperature = temperature_max;
    return temperature;
}

int32_t BME280_CompensatePressure(BME280* bme280)
{
    // Set up variables
    int32_t var1;
    int32_t var2;
    int32_t var3;
    int32_t var4;
    uint32_t var5;
    uint32_t pressure;
    uint32_t pressure_min = 30000;
    uint32_t pressure_max = 110000;

    // Get pointer to uncompensated data structure
    BME280_Uncomp_Data* uncomp_data = &bme280->uncomp_data;
    // Get pointer to calibration data
    BME280_Calib_Data* calib_data = &bme280->calib_data;

    var1 = (((int32_t)calib_data->t_fine) / 2) - (int32_t)64000;
    var2 = (((var1 / 4) * (var1 / 4)) / 2048) * ((int32_t)calib_data->dig_P6);
    var2 = var2 + ((var1 * ((int32_t)calib_data->dig_P5)) * 2);
    var2 = (var2 / 4) + (((int32_t)calib_data->dig_P4) * 65536);
    var3 = (calib_data->dig_P3 * (((var1 / 4) * (var1 / 4)) / 8192)) / 8;
    var4 = (((int32_t)calib_data->dig_P2) * var1) / 2;
    var1 = (var3 + var4) / 262144;
    var1 = (((32768 + var1)) * ((int32_t)calib_data->dig_P1)) / 32768;

    /* avoid exception caused by division by zero */
    if (var1)
    {
        var5 = (uint32_t)((uint32_t)1048576) - uncomp_data->pressure;
        pressure = ((uint32_t)(var5 - (uint32_t)(var2 / 4096))) * 3125;
        if (pressure < 0x80000000)
        {
            pressure = (pressure << 1) / ((uint32_t)var1);
        }
        else
        {
            pressure = (pressure / (uint32_t)var1) * 2;
        }
        var1 = (((int32_t)calib_data->dig_P9) * ((int32_t)(((pressure / 8) * (pressure / 8)) / 8192))) / 4096;
        var2 = (((int32_t)(pressure / 4)) * ((int32_t)calib_data->dig_P8)) / 8192;
        pressure = (uint32_t)((int32_t)pressure + ((var1 + var2 + calib_data->dig_P7) / 16));
        if (pressure < pressure_min)
        {
            pressure = pressure_min;
        }
        else if (pressure > pressure_max)
        {
            pressure = pressure_max;
        }
    }
    else
    {
        pressure = pressure_min;
    }

    return pressure;
}

uint32_t BME280_CompensateHumidity(BME280* bme280)
{
    // Set up variables
    int32_t var1;
    int32_t var2;
    int32_t var3;
    int32_t var4;
    int32_t var5;
    uint32_t humidity;
    uint32_t humidity_max = 102400;

    // Get pointer to uncompensated data structure
    BME280_Uncomp_Data* uncomp_data = &bme280->uncomp_data;
    // Get pointer to calibration data
    BME280_Calib_Data* calib_data = &bme280->calib_data;

    var1 = calib_data->t_fine - ((int32_t)76800);
    var2 = (int32_t)(uncomp_data->humidity * 16384);
    var3 = (int32_t)(((int32_t)calib_data->dig_H4) * 1048576);
    var4 = ((int32_t)calib_data->dig_H5) * var1;
    var5 = (((var2 - var3) - var4) + (int32_t)16384) / 32768;
    var2 = (var1 * ((int32_t)calib_data->dig_H6)) / 1024;
    var3 = (var1 * ((int32_t)calib_data->dig_H3)) / 2048;
    var4 = ((var2 * (var3 + (int32_t)32768)) / 1024) + (int32_t)2097152;
    var2 = ((var4 * ((int32_t)calib_data->dig_H2)) + 8192) / 16384;
    var3 = var5 * var2;
    var4 = ((var3 / 32768) * (var3 / 32768)) / 128;
    var5 = var3 - ((var4 * ((int32_t)calib_data->dig_H1)) / 16);
    var5 = (var5 < 0 ? 0 : var5);
    var5 = (var5 > 419430400 ? 419430400 : var5);
    humidity = (uint32_t)(var5 / 4096);
    if (humidity > humidity_max)
    {
        humidity = humidity_max;
    }

    return humidity;
}

BME280_ErrorCode BME280_NullPtrCheck(const BME280* bme280)
{
    BME280_ErrorCode error;
    if (bme280 == NULL)
    {
        error = BME280_E_NULL_PTR;
    }
    else
    {
        error = BME280_OK;
    }
    return error;
}

/*
BME280_ErrorCode BME280_ReadRegister(uint8_t register_address, uint8_t* value)
{
    BME280_ErrorCode error;

    error = BME280_I2C_Interface_ReadRegister(BME280_I2C_ADDRESS,
                                              register_address,
                                              value);
    return error;
}
*/

void BME280_DefaultInitRegisters(BME280* bme280, uint8_t array[])
{
    /*
    *   DEFAULT parameters settings are choosen by BME280 datasheet section 3.5.3
    *   These parameters are preferred for "INDOOR NAVIGATION"
    */
    // Temporary variables
    uint8_t h_ovrs        = 0;
    uint8_t t_ovrs        = 0;
    uint8_t p_ovrs        = 0;
    uint8_t sb_time       = 0;
    uint8_t filt_coeff    = 0;

    // Reading oversampling default values and set
    h_ovrs = H_OSR;
    t_ovrs = T_OSR;
    p_ovrs = P_OSR;
    /*
     *  Defaulf values oversampling
     *      HUM:    1
     *      PRESS:  2
     *      TEMP:   16
     */
    if((h_ovrs == BME280_OVERSAMPLING_1X) && (t_ovrs == BME280_OVERSAMPLING_2X) && (p_ovrs == BME280_OVERSAMPLING_16X))
    {
        BME280_SetHumidityOversampling(bme280, h_ovrs);
        BME280_SetTemperatureOversampling(bme280, t_ovrs);
        BME280_SetPressureOversampling(bme280, p_ovrs);

        // buffer initialization
        array[1] = bme280->settings.osr_h;
        array[2] = bme280->settings.osr_t;
        array[3] = bme280->settings.osr_p;
    }

    // Reading stand-by time default value and set
    sb_time = SB_TIME;
    /*
     *  Defaulf value for Stand-by time is: 0.5 ms
     */
    if(sb_time == BME280_TSTANBDY_0_5_MS)
    {
        BME280_SetStandbyTime(bme280, sb_time);

        // buffer init
        array[4] = bme280->settings.stanby_time;
    }

    // Reading filter coeff default value and set
    filt_coeff = FILT;
    /*
     *  Defaulf value for Filt Coeff is: 16
     */
    if(filt_coeff == BME280_FILTER_COEFF_16)
    {
        BME280_SetIIRFilter(bme280, filt_coeff);

        // buffer init
        array[5] = bme280->settings.filter;
    }

    // Init BME280 in Normal Mode operation!
    BME280_SetNormalMode(bme280);
}


/*
*   Function which sets and saves in FLASH
*       - Humidity, temperature, pressure oversampling
*       - Stand-by time
*       - IIR filter coefficient
*
*   \param[in] bme280: pointer to bme280
*   \param[in] array[]: pointer to the array of parameters
* --------------------------------------------------------------------------------
*   \return void
*/
void BME280_SetRegisters(BME280* bme280, uint8_t array[]) {

    // Temporary variables
    BME280_ErrorCode error;
    uint8_t h_ovrs        = array[1];
    uint8_t t_ovrs        = array[2];
    uint8_t p_ovrs        = array[3];
    uint8_t sb_time       = array[4];
    uint8_t filt_coeff    = array[5];

    /* ----------- FLASH MEMORY ------------
    __disable_irq();

    // Unlock Flash memory for writing
    HAL_FLASH_Unlock();

    //__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_SIZERR |
    					   //FLASH_FLAG_PGSERR | FLASH_FLAG_MISERR | FLASH_FLAG_FASTERR | FLASH_FLAG_OPTVERR);

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

    HAL_FLASH_Lock();

    // Assuming FLASH_H_OSR, FLASH_T_OSR, etc. are located within the same sector
	EraseInitStruct.TypeErase = FLASH_TYPEERASE_PAGES;
	EraseInitStruct.Banks = FLASH_BANK_1;
	EraseInitStruct.Page = 128;  // Set the page number (change this according to your MCU)
	EraseInitStruct.NbPages = 1;  // Erase only 1 page

	HAL_FLASH_Unlock();

    // Perform Flash sector erase
	if (HAL_FLASHEx_Erase(&EraseInitStruct, &PageError) != HAL_OK) {
		// Handle error: Flash erase failed
		uint32_t flash_error = HAL_FLASH_GetError();
		//Error_Handler();
	}
	else{
		// Wait until Flash operation is not busy
		while (__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY));
	}

	HAL_FLASH_Lock();

	__enable_irq();

	HAL_Delay(50);
	*/

    // Set registers
    error = BME280_SetHumidityOversampling(bme280, h_ovrs);
    if (error == BME280_OK) {
        array[1] = bme280->settings.osr_h;
        //HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, FLASH_H_OSR, (uint64_t)array[1]);
        H_OSR = h_ovrs;
    }

    error = BME280_SetTemperatureOversampling(bme280, t_ovrs);
    if (error == BME280_OK) {
        array[2] = bme280->settings.osr_t;
        //HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, FLASH_T_OSR, (uint64_t)array[2]);
        T_OSR = t_ovrs;
    }

    error = BME280_SetPressureOversampling(bme280, p_ovrs);
    if (error == BME280_OK) {
        array[3] = bme280->settings.osr_p;
        //HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, FLASH_P_OSR, (uint64_t)array[3]);
        P_OSR = p_ovrs;
    }

    error = BME280_SetStandbyTime(bme280, sb_time);
    if (error == BME280_OK) {
        array[4] = bme280->settings.stanby_time;
        //HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, FLASH_SB_TIME, (uint64_t)array[4]);
        SB_TIME = sb_time;
    }

    error = BME280_SetIIRFilter(bme280, filt_coeff);
    if (error == BME280_OK) {
        array[5] = bme280->settings.filter;
        //HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, FLASH_FILT, (uint64_t)array[5]);
        FILT = filt_coeff;
    }

    // Lock Flash memory after writing
    //HAL_FLASH_Lock();

    // Init BME280 in Normal Mode operation!
    BME280_SetNormalMode(bme280);

}


void BME280_SendDefaultSettings(uint8_t array[])
{
    // Init Header and Tail
    array[0]                             = BME280_ACTUAL_SETTINGS_HEADER;
    array[BME280_DEF_SETTING_PACKET - 1] = BME280_ACTUAL_SETTINGS_TAIL;

    // Send buffer
    HAL_UART_Transmit(&huart2, array, BME280_DEF_SETTING_PACKET, 20);
}

void BME280_SendNewSettings(uint8_t array[])
{
    // Send buffer
	HAL_UART_Transmit(&huart2, array, BME280_DEF_SETTING_PACKET, 20);

}


BME280_ErrorCode BME280_I2C_Interface_IsDeviceConnected(BME280* bme280){

	//uint8_t data_rx;
    // Send a casual register address just to see if the device is connected
    if(HAL_I2C_IsDeviceReady(&hi2c1, bme280->address, 5, 100) != HAL_OK){

		// Return error code
		return  BME280_E_DEV_NOT_FOUND;
	}

    return BME280_OK;

}


void BME280_SetDeviceAddress(BME280* bme280, uint8_t device_address){

	bme280->address = device_address;

}

/* [] END OF FILE */
