/*
 * Interrupts.h
 *
 *  Created on: Dec 5, 2024
 *      Author: veget
 */

#ifndef INC_INTERRUPTS_H_
	#define INC_INTERRUPTS_H_

	// =============================================
    //                   INCLUDES
    // =============================================

	#include "main.h"

	// =============================================
    //                 STATE MACROS
    // =============================================

    /**
    *   \brief Idle state: wait for user input.
    */
    #define IDLE        0

    /**
    *   \brief Sensing state: perform measurement.
    */
    #define SENSING     1

	/**
	* 	\brief Heating state: heating of the chamber.
	*/
	#define HEATING		2

	// =============================================
    //                 GUI MACROS
    // =============================================

	#define DATA_GAS_ENV_SIZE   40      ///< Resistance values + BME environmental variables + PID Voltage
	#define DATA_BUFFER_SIZE    1+DATA_GAS_ENV_SIZE+1		///< header + data + tail

	#define DATA_TEMP_SIZE		1+1+32/8+32/8+1		///< header + temp_ref + temp_real + tail

	#define TIMER_PERIOD		1000

	// =============================================
    //                 GENERAL MACROS
    // =============================================

	#define HIGH                1       ///< Logic state for hydraulic management

    #define LOW                 0       ///< Logic state for hydraulic management

	// =============================================
    //               GLOBALS & FLAGS
    // =============================================

    extern uint8_t state;         ///< Keeps track of the state we're in

    extern uint8_t flag_push;     ///< Flag that tells the button has been pushed
    extern uint8_t flag_rx;       ///< Flag that tells a byte has been received

    extern uint8_t flag_timer_500;    ///< Flag that tells 500ms have passed
    extern uint8_t flag_onesec;       ///< Flag that tells 1 sec have passed
    extern uint8_t flag_fivesec;	  ///< Flag that tells 1 sec have passed
    extern uint8_t count_onesec;      ///< Counter to keep track of each 1000ms passed and used to set flag_onesec
    extern uint8_t count_fivesec;	  ///< Counter to keep track of each 5000ms passed and used to set flag_fivesec

    extern uint8_t flag_adc;

    extern uint8_t flag_i2c_tx;
    extern uint8_t flag_i2c_rx;

    extern uint8_t flag_uart_tx;

    extern uint8_t flag_stream;
    extern uint8_t flag_read_bme;
    extern uint8_t flag_read_data;

    extern TIM_HandleTypeDef htim6;

    extern ADC_HandleTypeDef hadc1;

    extern I2C_HandleTypeDef hi2c1;

    extern uint8_t GlobalBuffer[DATA_BUFFER_SIZE]; ///< Buffer containing data to be sent @2Hz to GUI

    // =============================================
	//                  FUNCTIONS
	// =============================================

    /**
	 * \brief UART ISR.
	 *
	 * ISR of the UART that is used to pilot remotely the device based on commands received
	*/
    void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

	/**
	 * \brief Timer ISR triggered every 500ms.
	*/
    void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);

    /**
	 * \brief ADC ISR triggered when the conversion is completed.
	*/
    void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);

    /**
	 * \brief I2C ISR triggered when data has been sent.
	*/
    void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c);

    /**
	 * \brief I2C ISR triggered when data has been received.
	*/
	void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c);

    /**
	 * \brief Function that resets the timer.
	 *
	 * \param[in] void
	 * \return void
	*/
	void Reset_TIMER(void);

#endif /* INC_INTERRUPTS_H_ */
