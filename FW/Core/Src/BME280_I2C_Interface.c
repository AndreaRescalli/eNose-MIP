/*
 * BME280_I2C_Interface.c
 *
 *  Created on: Dec 10, 2024
 *      Author: veget
 */

#include "BME280.h"
#include "BME280_ErrorCodes.h"
#include "BME280_I2C_Interface.h"
#include "string.h"
#include "stdio.h"

BME280_ErrorCode BME280_I2C_Interface_Start(void)
{
    // Start I2C peripheral
    HAL_I2C_MspInit(&hi2c1);
    HAL_I2C_Init(&hi2c1);
    // Return no error since start function does not return any error
    return BME280_OK;
}

BME280_ErrorCode BME280_I2C_Interface_Stop(void)
{
    // Stop I2C peripheral
	HAL_I2C_MspDeInit(&hi2c1);
	HAL_I2C_DeInit(&hi2c1);
	HAL_I2C_Master_Abort_IT(&hi2c1, BME280_1_I2C_ADDRESS);
	HAL_I2C_Master_Abort_IT(&hi2c1, BME280_2_I2C_ADDRESS);
    // Return no error since stop function does not return any error
    return BME280_OK;
}

BME280_ErrorCode BME280_I2C_Interface_ReadRegister(uint8_t device_address,
												   uint8_t register_address,
												   uint8_t* data_rx){
	uint8_t data_tx = register_address;
    // Write address of register to be read
    if(HAL_I2C_Master_Transmit_DMA(&hi2c1, device_address, &data_tx, sizeof(data_tx)) != HAL_OK){
    	HAL_DMA_Abort(&hdma_i2c1_tx);
    	uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
    	//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

    	char log_buffer[128];
    	sprintf(log_buffer, "ERROR: I2C Transmit Error | Code: 0x%08lX\r\n", error_I2C);
    	HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

    	// Return error code
    	return  BME280_E_COMM_FAIL;
    }

    while(!flag_i2c_tx);
    flag_i2c_tx = 0;
    HAL_Delay(2);

    // Read data
	if(HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1) != HAL_OK){
		HAL_DMA_Abort(&hdma_i2c1_rx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
		//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

		char log_buffer[128];
		sprintf(log_buffer, "ERROR: I2C Receive Error | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		// Return error code
		return  BME280_E_COMM_FAIL;
	}

	while(!flag_i2c_rx);
	flag_i2c_rx = 0;
	HAL_Delay(2);

    return BME280_OK;
}


BME280_ErrorCode BME280_I2C_Interface_ReadRegisterMulti(uint8_t device_address,
														uint8_t register_address,
														uint8_t* data_rx,
														uint8_t length){
	uint8_t data_tx = register_address;
	// Write address of register to be read
	if(HAL_I2C_Master_Transmit_DMA(&hi2c1, device_address, &data_tx, sizeof(data_tx)) != HAL_OK){
		HAL_DMA_Abort(&hdma_i2c1_tx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
		//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

		char log_buffer[128];
		sprintf(log_buffer, "ERROR: I2C Transmit Error | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		// Return error code
		return  BME280_E_COMM_FAIL;
	}

	while(!flag_i2c_tx);
	flag_i2c_tx = 0;
	HAL_Delay(2);

	// Read data
	if(HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, length) != HAL_OK){
		HAL_DMA_Abort(&hdma_i2c1_rx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
		//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

		char log_buffer[128];
		sprintf(log_buffer, "ERROR: I2C Receive Error | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		// Return error code
		return  BME280_E_COMM_FAIL;
	}

	while(!flag_i2c_rx);
	flag_i2c_rx = 0;
	HAL_Delay(2);

    return BME280_OK;
}


BME280_ErrorCode BME280_I2C_Interface_WriteRegister(uint8_t device_address,
                                        			uint8_t register_address,
													uint8_t data){
	uint8_t data_tx[2];
	data_tx[0] = register_address;
	data_tx[1] = data;
	// Write address of register to be overwritten
	if(HAL_I2C_Master_Transmit_DMA(&hi2c1, device_address, data_tx, sizeof(data_tx)) != HAL_OK){
		HAL_DMA_Abort(&hdma_i2c1_tx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);

		char log_buffer[128];
		sprintf(log_buffer, "ERROR: I2C Transmit Error | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		// Return error code
		return  BME280_E_COMM_FAIL;
	}

	while(!flag_i2c_tx);
	flag_i2c_tx = 0;
	HAL_Delay(2);

    return BME280_OK;
}


BME280_ErrorCode BME280_I2C_Interface_WriteRegisterMulti(uint8_t device_address,
                                        				 uint8_t register_address,
														 uint8_t* data,
														 uint8_t length){
	uint8_t data_tx[length + 1];
	data_tx[0] = register_address;
	/*
	for(uint8_t i=1; i<=sizeof(data); i++){
		data_tx[i] = data[i-1];
	}
	*/
	memcpy(&data_tx[1], data, length);
	// Write address of register to be overwritten
	if(HAL_I2C_Master_Transmit_DMA(&hi2c1, device_address, data_tx, sizeof(data_tx)) != HAL_OK){
		HAL_DMA_Abort(&hdma_i2c1_tx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);

		char log_buffer[128];
		sprintf(log_buffer, "ERROR: I2C Transmit Error | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart2, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		// Return error code
		return  BME280_E_COMM_FAIL;
	}

	while(!flag_i2c_tx);
	flag_i2c_tx = 0;
	HAL_Delay(2);

    return BME280_OK;
}


/* [] END OF FILE */
