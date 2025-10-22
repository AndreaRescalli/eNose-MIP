/*
 * BME280_I2C_Interface.h
 *
 *  Created on: Dec 10, 2024
 *      Author: veget
 */

#ifndef INC_BME280_I2C_INTERFACE_H_
	#define INC_BME280_I2C_INTERFACE_H_

	#include "main.h"
	#include "BME280.h"

	extern uint8_t data_tx;

	extern I2C_HandleTypeDef hi2c1;

	extern DMA_HandleTypeDef hdma_i2c1_tx;

	extern DMA_HandleTypeDef hdma_i2c1_rx;

	extern UART_HandleTypeDef huart2;

	 /** \brief Start the I2C peripheral.
    *
    *   This function starts the I2C peripheral so that it is ready to work.
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    */
    BME280_ErrorCode BME280_I2C_Interface_Start(void);

    /** \brief Stop the I2C peripheral.
    *
    *   This function stops the I2C peripheral from working.
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    */
    BME280_ErrorCode BME280_I2C_Interface_Stop(void);

    /**
    *   \brief Read one byte over I2C.
    *
    *   This function performs a complete reading operation over I2C from a single
    *   register.
    *   \param[in] device_address I2C address of the device to talk to.
    *   \param[in] register_address Address of the register to be read.
    *   \param[out] data Pointer to a variable where the byte will be saved.
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    *   \retval BME280_I2C_ERROR -> Error during I2C communication
    */
    BME280_ErrorCode BME280_I2C_Interface_ReadRegister(uint8_t device_address,
                                            uint8_t register_address,
											uint8_t* data_rx);

    /**
    *   \brief Read multiple bytes over I2C.
    *
    *   This function performs a complete reading operation over I2C from multiple
    *   registers.
    *   \param[in] device_address I2C address of the device to talk to.
    *   \param[in] register_address Address of the first register to be read.
    *   \param[in] register_count Number of registers we want to read.
    *   \param[out] data Pointer to an array where data will be saved.
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    *   \retval BME280_I2C_ERROR -> Error during I2C communication
    */
    BME280_ErrorCode BME280_I2C_Interface_ReadRegisterMulti(uint8_t device_address,
                                                uint8_t register_address,
                                                uint8_t* data_rx,
												uint8_t length);
    /**
    *   \brief Write a byte over I2C.
    *
    *   This function performs a complete writing operation over I2C to a single
    *   register.
    *   \param[in] device_address I2C address of the device to talk to.
    *   \param[in] register_address Address of the register to be written.
    *   \param[in] data Data to be written
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    *   \retval BME280_I2C_ERROR -> Error during I2C communication
    */
    BME280_ErrorCode BME280_I2C_Interface_WriteRegister(uint8_t device_address,
                                            uint8_t register_address,
                                            uint8_t data);

    /**
    *   \brief Write multiple bytes over I2C.
    *
    *   This function performs a complete writing operation over I2C to multiple
    *   registers
    *   \param[in] device_address I2C address of the device to talk to.
    *   \param[in] register_address Address of the first register to be written.
    *   \param[in] register_count Number of registers that need to be written.
    *   \param[in] data Array of data to be written
    *   \return Result of function execution
    *   \retval BME280_OK -> Success
    *   \retval BME280_I2C_ERROR -> Error during I2C communication
    */
    BME280_ErrorCode BME280_I2C_Interface_WriteRegisterMulti(uint8_t device_address,
                                            uint8_t register_address,
                                            uint8_t* data,
											uint8_t length);


#endif /* INC_BME280_I2C_INTERFACE_H_ */
