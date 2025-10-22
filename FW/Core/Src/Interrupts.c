/*
 * Interrupts.c
 *
 *  Created on: Dec 5, 2024
 *      Author: veget
 */

// =============================================
//                   INCLUDES
// =============================================

#include "Interrupts.h"
#include "UART_COM.h"

uint8_t state = IDLE;         ///< Keeps track of the state we're in

uint8_t flag_push = 0;     ///< Flag that tells the button has been pushed
uint8_t flag_rx = 0;       ///< Flag that tells a byte has been received

uint8_t flag_timer_500;    ///< Flag that tells 500ms have passed
uint8_t flag_onesec;       ///< Flag that tells 1 sec have passed
uint8_t count_onesec;      ///< Counter to keep track of each 1000ms passed
uint8_t flag_fivesec;	   ///< Flag that tells 5 sec have passed
uint8_t count_fivesec;	   ///< Counter to keep track of each 5000ms passed

uint8_t flag_adc = 0;

uint8_t flag_i2c_tx = 0;
uint8_t flag_i2c_rx = 0;

uint8_t flag_uart_tx = 0;

uint8_t flag_stream = 0;
uint8_t flag_read_bme = 0;
uint8_t flag_read_data = 0;

volatile uint8_t flag_settings = 0;


/**
 * \brief UART ISR.
 *
 * ISR of the UART that is used to pilot remotely the device based on commands received
*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){

    // Check UART status
	if(huart == &huart1 || huart == &huart2){
        // If we have received a byte, communicate it
        flag_rx = 1;
        control_rx_data();
    }

} // end ISR_RX


/**
 * \brief Timer ISR triggered every 500 ms.
*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){ //every 500ms we generate an interrupt

	if(htim == &htim6){

		flag_timer_500 = 1;
		count_onesec += 1;
		count_fivesec += 1;

		if((count_onesec%2) == 0) {		// 1 sec has passed
		  flag_onesec = 1;
		}

		if((count_fivesec%10) == 0){	// 5 secs have passed
			flag_fivesec = 1;
		}


	}
} // end ISR_TIMER


/**
 * \brief ADC ISR triggered at the end of conversion.
*/
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){	//ADC conversion finished

	if(hadc == &hadc1){

		flag_adc = 1;
	}

}


/**
 * \brief Function that resets the timer.
 *
 * \param[in] void
 * \return void
*/
void Reset_TIMER(void) {

    // Reset the timer
	HAL_TIM_Base_Stop_IT(&htim6);
	__HAL_TIM_SET_AUTORELOAD(&htim6, TIMER_PERIOD-1); // 500ms interrupt
    flag_timer_500 = 0;
    count_onesec = 0;
    flag_onesec  = 0;

} // end Reset_TIMER


/**
 * \brief I2C ISR triggered when data has been sent.
*/
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c){

	if(hi2c == &hi2c1){

		flag_i2c_tx = 1;
	}

}


/**
 * \brief I2C ISR triggered when data has been received.
*/
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c){

	if(hi2c == &hi2c1){

		flag_i2c_rx = 1;
	}

}


/**
 * \brief UART ISR triggered when data has been sent.
*/
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart){

	if(huart == &huart1 || huart == &huart2){

		flag_uart_tx = 1;
	}

}
