/*
 * UART_COM.h
 *
 *  Created on: Dec 5, 2024
 *      Author: veget
 */

#ifndef INC_UART_COM_H_
	#define INC_UART_COM_H_

	// =============================================
    //                   INCLUDES
    // =============================================

    #include "Interrupts.h"
	#include "BME280.h"
	#include "BME280_Macros.h"
    #include "stdio.h"
	#include "string.h"

	// =============================================
    //                    MACROS
    // =============================================

    #define RESET_SIZE          1+3+1          ///< Size of the reset buffer sent to GUI. header+sr_info+tail

    #define HEADER_PSOC_R_MEAS  0x0C   ///< Header for PSoC res measurements
    #define HEADER_RESET        0x00   ///< Header for reset packet
    //#define HEADER_CALIBRATION  0x01   ///< Header for potentiometer values packet
	#define HEADER_TEMPERATURE	0x02

    #define TAIL_MEAS_PACKETS   0xFF   ///< Identifier tail for measurements
    #define TAIL_RESET          0x0F   ///< Identifier tail for reset packet
    //#define TAIL_CALIBRATION    0x1F   ///< Identifier tail for potentiometer values packet
	#define TAIL_TEMPERATURE    0x2F

	#define TEMP_REF			30

	// =============================================
    //               GLOBALS & FLAGS
    // =============================================

	extern char ch_rx;   // Stores the received byte
	extern uint8_t string_init[12];

	extern uint8_t temp_ref;

	extern uint32_t mean_temp;

	extern uint32_t mean_press;

	extern uint32_t mean_hum;

	extern uint8_t HeatingBuffer[DATA_TEMP_SIZE];

	extern uint8_t GlobalBuffer[DATA_BUFFER_SIZE]; ///< Buffer containing data to be sent @100Hz to GUI

	extern uint8_t flag_sensor;

	extern UART_HandleTypeDef huart2;

	extern UART_HandleTypeDef huart1;


	// =============================================
	//                   FUNCTIONS
	// =============================================

	/**
     * \brief Function that checks the received data.
     *
     * \param[in] void
     * \return void
    */
	void control_rx_data(void);

#endif /* INC_UART_COM_H_ */
