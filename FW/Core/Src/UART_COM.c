/*
 * UART_COM.c
 *
 *  Created on: Dec 5, 2024
 *      Author: veget
 */

// =============================================
//                   INCLUDES
// =============================================

#include "UART_COM.h"
#include "Hydraulic_System.h"

// =============================================
//                   VARIABLES
// =============================================

char ch_rx = 0;   // Stores the received byte
uint8_t string_init[12] = "Thesis $$$\r\n";

uint8_t temp_ref = TEMP_REF;

uint32_t mean_temp;

uint32_t mean_press;

uint32_t mean_hum;

uint8_t HeatingBuffer[DATA_TEMP_SIZE];

uint8_t GlobalBuffer[DATA_BUFFER_SIZE]; ///< Buffer containing data to be sent @100Hz to GUI

uint8_t flag_sensor = 0;

char log_buffer[128];

/**
 * \brief Function that checks the received data.
 *
 * \param[in] void
 * \return void
*/
void control_rx_data(void) {
    if(flag_rx) {

    	//if(HAL_UART_Receive_DMA(&huart2, (uint8_t*) &ch_rx, 1) != HAL_OK) Error_Handler();
    	if(HAL_UART_Receive_DMA(&huart1, (uint8_t *) &ch_rx, 1) != HAL_OK) Error_Handler();

        flag_rx = 0;

        switch(ch_rx){

        	case 'v':
        		// Connection string sent
        		HAL_UART_Transmit_DMA(&huart1, string_init, sizeof(string_init));
        		break;

        	case 'r':
        		// User started the resistance measurements and the BME280 reading
				state = SENSING;

				if(!flag_stream){
					flag_stream = 1;

					Reset_TIMER();
					HAL_TIM_Base_Start_IT(&htim6);
				}
				break;

        	case 's':
        		flag_stream = 0;
				state = IDLE;

				Reset_TIMER();
				break;

        	case 'h':
				// Pump and Valve (IN) activation
				PumpIN(STATE_ON);
				HAL_Delay(5);
				ValveIN(STATE_ON);

				// Pump and Valve (OUT) disable
				PumpOUT(STATE_OFF);
				ValveOUT(STATE_OFF);

				break;

			case 'y':
				// Pump and Valve (IN) disable
				PumpIN(STATE_OFF);
				ValveIN(STATE_OFF);

				// Pump and Valve (OUT) activation
				PumpOUT(STATE_ON);
				HAL_Delay(5);
				ValveOUT(STATE_ON);

				break;

			case 'e':
				// Pump and Valve (IN) activation
				PumpIN(STATE_ON);
				HAL_Delay(5);
				ValveIN(STATE_ON);

				// Pump and Valve (OUT) activation
				PumpOUT(STATE_ON);
				HAL_Delay(5);
				ValveOUT(STATE_ON);

				break;

			case 'i':
				// Pump and Valve (IN) disable
				PumpIN(STATE_OFF);
				ValveIN(STATE_OFF);

				// Pump and Valve (OUT) disable
				PumpOUT(STATE_OFF);
				ValveOUT(STATE_OFF);

				break;

			case '+':
				//increase the reference temperature
				temp_ref += 1;
				HeatingBuffer[1] = temp_ref;	//reference temperature

				/*
				sprintf(log_buffer, "temp +1°C\r\n");
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*)log_buffer, strlen(log_buffer));
				*/
				HAL_UART_Transmit_DMA(&huart1, (uint8_t*)HeatingBuffer, DATA_TEMP_SIZE);

				break;

			case '-':
				//decrease the reference temperature
				temp_ref -= 1;
				HeatingBuffer[1] = temp_ref;	//reference temperature

				/*
				sprintf(log_buffer, "temp +1°C\r\n");
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*)log_buffer, strlen(log_buffer));
				*/
				HAL_UART_Transmit_DMA(&huart1, (uint8_t*)HeatingBuffer, DATA_TEMP_SIZE);

				break;

			case 't':
				state = HEATING;

				if(!flag_stream){
					flag_stream = 1;

					Reset_TIMER();
					HAL_TIM_Base_Start_IT(&htim6);
				}

				break;

			case 'm':
				mux_S1 = CH_10k;
				HAL_Delay(10);

				break;

			case 'n':
				mux_S1 = CH_4k7;
				HAL_Delay(10);

				break;

			case 'o':
				mux_S2 = CH_10k;
				HAL_Delay(10);

				break;

			case 'p':
				mux_S2 = CH_4k7;
				HAL_Delay(10);

				break;

			default:
				break;
        }
    }
} // end control_rx_data
