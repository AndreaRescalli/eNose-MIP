/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Interrupts.h"
#include "UART_COM.h"
#include "R_driver.h"
#include "Peltier_Driver.h"
#include "BME280.h"
#include "Hydraulic_System.h"
#include "Utils.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

DAC_HandleTypeDef hdac1;
DMA_HandleTypeDef hdma_dac_ch1;
DMA_HandleTypeDef hdma_dac_ch2;

I2C_HandleTypeDef hi2c1;
DMA_HandleTypeDef hdma_i2c1_rx;
DMA_HandleTypeDef hdma_i2c1_tx;

TIM_HandleTypeDef htim6;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart1_tx;
DMA_HandleTypeDef hdma_usart2_rx;
DMA_HandleTypeDef hdma_usart2_tx;

/* USER CODE BEGIN PV */

	int16_t Vref_S1 = 0;
	int16_t Vsense_S1 = 0;
	int16_t Vref_S2 = 0;
	int16_t Vsense_S2 = 0;

	double R_sense_S1 = 0.0;
	double R_sense_S2 = 0.0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_DAC1_Init(void);
static void MX_TIM6_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  state = IDLE;
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_DAC1_Init();
  MX_TIM6_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

	// Initialization of DAC channel for resistance measurement
	DAC_Init();

	HAL_Delay(10);

	// MUX enable and setting default settings
	update_mux_res(CH_10k, CH_10k);

	// Initialization of DAC channel for Peltier cells drivers
	Peltier_Init();

	HAL_Delay(1000);

	HAL_UART_Receive_DMA(&huart1, (uint8_t*) &ch_rx, 1);
	//HAL_UART_Receive_DMA(&huart2, (uint8_t*) &ch_rx, 1);

	// =============================================
	//               SEND RESET BUFFER
	// =============================================
	uint8_t target_sr = 2; // Hz at which we will send data
	uint8_t reset_buffer[RESET_SIZE] = {0};
	reset_buffer[0]                  = HEADER_RESET;
	reset_buffer[1]                  = target_sr; // FDC1004Q data display rate
	reset_buffer[2]                  = 1;         // PSoC-C data display rate (we use flag_onesec so it's 1 Hz)
	reset_buffer[3]                  = 2;         // PSoC-R data display rate (we use flag_500 so it's 2 Hz)
	reset_buffer[RESET_SIZE-1]       = TAIL_RESET;
	HAL_UART_Transmit_DMA(&huart1, (uint8_t *) reset_buffer, RESET_SIZE);

	while(!flag_uart_tx);
	flag_uart_tx = 0;
	HAL_Delay(10);

	// Reset hydraulic system
	// Pump and Valve (IN) disable
	PumpIN(STATE_OFF);
	ValveIN(STATE_OFF);

	// Pump and Valve (OUT) disable
	PumpOUT(STATE_OFF);
	ValveOUT(STATE_OFF);

	BME280_ErrorCode error;

	BME280 bme280_1;

	BME280 bme280_2;

	uint8_t BME280_ActualSettings[BME280_DEF_SETTING_PACKET];

	//uint8_t BME280_SettingsBuffer[BME280_SETTINGS_PACKET];

	BME280_ActualSettings[0]                             = BME280_ACTUAL_SETTINGS_HEADER;
	BME280_ActualSettings[1]                             = H_OSR;
	BME280_ActualSettings[2]                             = T_OSR;
	BME280_ActualSettings[3]                             = P_OSR;
	BME280_ActualSettings[4]                             = SB_TIME;
	BME280_ActualSettings[5]                             = FILT;
	BME280_ActualSettings[BME280_DEF_SETTING_PACKET - 1] = BME280_ACTUAL_SETTINGS_TAIL;

	//uint8_t temp_settings[BME280_DEF_SETTING_PACKET] = {0};

	HeatingBuffer[0] = HEADER_TEMPERATURE;
	HeatingBuffer[1] = temp_ref;	//reference temperature
	HeatingBuffer[3] = PID_volt;
	HeatingBuffer[DATA_TEMP_SIZE-1] = TAIL_TEMPERATURE;

	GlobalBuffer[0]                    = HEADER_PSOC_R_MEAS;
	GlobalBuffer[DATA_BUFFER_SIZE - 1] = TAIL_MEAS_PACKETS;

	// setting device address for both BME280
	BME280_SetDeviceAddress(&bme280_1, BME280_1_I2C_ADDRESS);

	BME280_SetDeviceAddress(&bme280_2, BME280_2_I2C_ADDRESS);

	// ------------ checking device 1 ------------
	/*
	char log_buffer[128];
	sprintf(log_buffer, "Checking Device 1\r\n");
	HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

	while(!flag_uart_tx);
	flag_uart_tx = 0;
	HAL_Delay(5);
	*/
	error = BME280_I2C_Interface_IsDeviceConnected(&bme280_1);

	if(error == BME280_OK){

		// Device is ready
		/*
		sprintf(log_buffer, "DEVICE CONNECTED\r\n");
		HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

		while(!flag_uart_tx);
		flag_uart_tx = 0;
		HAL_Delay(5);
		*/

		// Start BME280 operation
		error = BME280_Start(&bme280_1);

		if (error == BME280_OK) {

			//Device has been started
			/*
			sprintf(log_buffer, "BME280 started\r\n");
			HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

			while(!flag_uart_tx);
			flag_uart_tx = 0;
			HAL_Delay(5);
			*/

			// BME280 Registers initialization
			BME280_SetRegisters(&bme280_1, BME280_ActualSettings);

		}
		else {
			/*
			sprintf(log_buffer, "Could not initialize sensor\r\n");
			HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

			while(!flag_uart_tx);
			flag_uart_tx = 0;
			HAL_Delay(5);
			*/
		}
	}
	else{
		/*
		HAL_DMA_Abort(&hdma_i2c1_tx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
		//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

		sprintf(log_buffer, "ERROR: Device not found | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart1, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		while(!flag_uart_tx);
		flag_uart_tx = 0;
		HAL_Delay(5);
		*/
	}


	// ------------ checking device 2 ------------
	/*
	sprintf(log_buffer, "Checking Device 2\r\n");
	HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

	while(!flag_uart_tx);
	flag_uart_tx = 0;
	HAL_Delay(5);
	*/

	error = BME280_I2C_Interface_IsDeviceConnected(&bme280_2);

	if(error == BME280_OK){

		// Device is ready
		/*
		sprintf(log_buffer, "DEVICE CONNECTED\r\n");
		HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

		while(!flag_uart_tx);
		flag_uart_tx = 0;
		HAL_Delay(5);
		*/

		// Start BME280 operation
		error = BME280_Start(&bme280_2);

		if (error == BME280_OK) {

			//Device has been started
			/*
			sprintf(log_buffer, "BME280 started\r\n");
			HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

			while(!flag_uart_tx);
			flag_uart_tx = 0;
			HAL_Delay(5);
			*/

			// BME280 Registers initialization
			BME280_SetRegisters(&bme280_2, BME280_ActualSettings);

		}
		else {
			/*
			sprintf(log_buffer, "Could not initialize sensor\r\n");
			HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));

			while(!flag_uart_tx);
			flag_uart_tx = 0;
			HAL_Delay(5);
			*/
		}
	}
	else{
		/*
		HAL_DMA_Abort(&hdma_i2c1_tx);
		uint32_t error_I2C = HAL_I2C_GetError(&hi2c1);
		//uint32_t status = HAL_I2C_Master_Receive_DMA(&hi2c1, device_address+1, data_rx, 1);

		sprintf(log_buffer, "ERROR: Device not found | Code: 0x%08lX\r\n", error_I2C);
		HAL_UART_Transmit(&huart1, (uint8_t*)log_buffer, strlen(log_buffer), 20);

		while(!flag_uart_tx);
		flag_uart_tx = 0;
		HAL_Delay(5);
		*/
	}

	// Calibrate The ADC On Power-Up For Better Accuracy
	HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);

	//uint32_t start_time = 0;
	//uint32_t elapsed_time = 0;

	//uint8_t k = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	if(state == SENSING) {

		update_mux_res(mux_S1, mux_S2);

		while(state == SENSING) {

			if(flag_timer_500) {

				flag_timer_500 = 0;

				// measure sensor 1
				measure_Voltage(DAC_OFF);
				Voffset[0] = ADC_values[0];
				Voffset[1] = ADC_values[1];
				Voffset[2] = ADC_values[2];
				Voffset[3] = ADC_values[3];
				measure_Voltage(DAC_ON); // the voltage of the DAC must be 1V
				Vmeasured[0] = ADC_values[0];
				Vmeasured[1] = ADC_values[1];
				Vmeasured[2] = ADC_values[2];
				Vmeasured[3] = ADC_values[3];
				// Account for the offset by subtracting Voffset from Vmeasured
				Vref_S1 = Vmeasured[REF_CH_S1] - Voffset[REF_CH_S1];
				Vsense_S1 = (Vmeasured[SENSE_CH_S1] - Voffset[SENSE_CH_S1]) - (Vmeasured[REF_CH_S1] - Voffset[REF_CH_S1]);
				//R_sense_S1 += (Vsense_S1/(float) (Vref_S1)) * R_ref_S1;
				R_sense_S1 = (Vsense_S1/(float) (Vref_S1)) * R_ref_S1;

				HAL_Delay(100);

				// measure sensor 2
				measure_Voltage(DAC_OFF);
				Voffset[0] = ADC_values[0];
				Voffset[1] = ADC_values[1];
				Voffset[2] = ADC_values[2];
				Voffset[3] = ADC_values[3];
				measure_Voltage(DAC_ON); // the voltage of the DAC must be 1V
				Vmeasured[0] = ADC_values[0];
				Vmeasured[1] = ADC_values[1];
				Vmeasured[2] = ADC_values[2];
				Vmeasured[3] = ADC_values[3];
				// Account for the offset by subtracting Voffset from Vmeasured
				Vref_S2 = Vmeasured[REF_CH_S2] - Voffset[REF_CH_S2];
				Vsense_S2 = (Vmeasured[SENSE_CH_S2] - Voffset[SENSE_CH_S2]) - (Vmeasured[REF_CH_S2] - Voffset[REF_CH_S2]);
				//R_sense_S2 += (Vsense_S2/(float) (Vref_S2)) * R_ref_S2;
				R_sense_S2 = (Vsense_S2/(float) (Vref_S2)) * R_ref_S2;

				//}

				// BME280 data sampling
				error = BME280_ReadData(&bme280_1, BME280_ALL_COMP);

				if (error == BME280_OK) {
					flag_read_bme = 1;
				}
				else{
					//sprintf(log_buffer, "Data not read from device 1\r\n");
					//HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
				}

				error = BME280_ReadData(&bme280_2, BME280_ALL_COMP);

				/*
				while(!flag_uart_tx);
				flag_uart_tx = 0;
				*/
				HAL_Delay(50);

				if (error != BME280_OK) {
					flag_read_bme = 0;

					//sprintf(log_buffer, "Data not read from device 2\r\n");
					//HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
				}

				if(flag_read_bme){
					flag_read_data = 1;

					//sprintf(log_buffer, "Data read from both devices\r\n");
					//HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
				}

			}	// end of flag_500

			if(flag_fivesec && flag_read_data && !flag_alarm_temp){

				flag_fivesec = 0;

				integer_part = (uint32_t)(mean_temp / 100);
				decimal_part = ((uint16_t)(mean_temp))%100;

				float temp_float = integer_part + ((float) decimal_part / 100);

				float err_prop = (float) temp_ref - temp_float;
				float err_int = err_int_old + (err_prop + err_prop_old) / 2;
				float err_der = err_prop - err_prop_old;

				PID_volt = BIAS_PID + (K_P * err_prop + K_I * (err_int * DELTA_T) + K_D * (err_der / DELTA_T));

				if(PID_volt > 3.0) PID_volt = 3;
				else if(PID_volt < 0) PID_volt = 0;

				Peltier_Start(PID_volt);

				err_prop_old = err_prop;
				err_int_old = err_int;

			}	// end of flag_fivesec

			// Send data
			if(flag_stream && flag_read_data) {

				BME_Data(&bme280_1);

				uint32_t temp1 = (GlobalBuffer[29] << 24
								 | GlobalBuffer[30] << 16
								 | GlobalBuffer[31] << 8
								 | GlobalBuffer[32]);

				uint32_t press1 = (GlobalBuffer[25] << 24
								  | GlobalBuffer[26] << 16
								  | GlobalBuffer[27] << 8
								  | GlobalBuffer[28]);

				uint32_t hum1 = (GlobalBuffer[33] << 24
								| GlobalBuffer[34] << 16
								| GlobalBuffer[35] << 8
								| GlobalBuffer[36]);

				BME_Data(&bme280_2);

				uint32_t temp2 = (GlobalBuffer[29] << 24
								 | GlobalBuffer[30] << 16
								 | GlobalBuffer[31] << 8
								 | GlobalBuffer[32]);

				uint32_t press2 = (GlobalBuffer[25] << 24
								  | GlobalBuffer[26] << 16
								  | GlobalBuffer[27] << 8
								  | GlobalBuffer[28]);

				uint32_t hum2 = (GlobalBuffer[33] << 24
								| GlobalBuffer[34] << 16
								| GlobalBuffer[35] << 8
								| GlobalBuffer[36]);

				if(temp1 > 500 && temp1 < 4000){
					flag_temp1 = 1;
				}
				if(temp2 > 500 && temp2 < 4000){
					flag_temp2 = 1;
				}

				if(flag_temp1 && flag_temp2){
					// average computation between the two BME280 sensors
					mean_temp = (temp1 + temp2) / 2;

					// Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp1 = 0;
					flag_temp2 = 0;
					flag_alarm_temp = 0;
				}
				else if(!flag_temp1 && flag_temp2){

					mean_temp = temp2;

					// Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp2 = 0;
					flag_alarm_temp = 0;
				}
				else if(flag_temp1 && !flag_temp2){

					mean_temp = temp1;

					//Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp1 = 0;
					flag_alarm_temp = 0;
				}
				else{
					HeatingBuffer[2] = 0; // Most significant byte
					HeatingBuffer[3] = 0;
					HeatingBuffer[4] = 0;
					HeatingBuffer[5] = 0; // Least significant byte

					flag_alarm_temp = 1;
				}

				// average computation between the two BME280 sensors
				mean_press = (press1 + press2) / 2;
				mean_hum = (hum1 + hum2) / 2;

				PID_raw = (uint32_t) (PID_volt * 100);

				// Data bundling
				BundleData(mean_temp, mean_press, mean_hum, R_ref_S1, R_ref_S2, R_sense_S1, R_sense_S2, PID_raw);

				HAL_UART_Transmit_DMA(&huart1, (uint8_t*)GlobalBuffer, DATA_BUFFER_SIZE);

				while(!flag_uart_tx);
				flag_uart_tx = 0;
				HAL_Delay(10);

				// Trasmission completed, reset flags
				flag_read_bme  = 0;
				flag_read_data = 0;
				R_sense_S1 = 0.0;
				R_sense_S2 = 0.0;

			} // end data streaming

		}	// end of while state SENSING

		DAC_Init();
		Peltier_Init();
		HAL_TIM_Base_Stop_IT(&htim6);

	}	// end of if state SENSING

	else if(state == HEATING){	// state = HEATING

		HeatingBuffer[1] = temp_ref;

		while(state == HEATING){

			if(flag_onesec){

				flag_onesec = 0;

				// BME280 data sampling
				error = BME280_ReadData(&bme280_1, BME280_ALL_COMP);

				if (error == BME280_OK) {
					flag_read_bme = 1;
				}
				else{
					/*
					sprintf(log_buffer, "Data not read from device 1\r\n");
					HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
					*/
				}

				HAL_Delay(200);

				error = BME280_ReadData(&bme280_2, BME280_ALL_COMP);

				if (error != BME280_OK) {
					flag_read_bme = 0;
					/*
					sprintf(log_buffer, "Data not read from device 2\r\n");
					HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
					*/
				}

				if(flag_read_bme){
					flag_read_data = 1;
					/*
					sprintf(log_buffer, "Data read from both devices\r\n");
					HAL_UART_Transmit_DMA(&huart1, (uint8_t*)log_buffer, strlen(log_buffer));
					*/
				}
				/*
				while(!flag_uart_tx);
				flag_uart_tx = 0;
				HAL_Delay(5);
				*/

			}	// end of flag_onesec

			if(flag_fivesec && flag_read_data && !flag_alarm_temp){

				flag_fivesec = 0;

				integer_part = (uint32_t)(mean_temp / 100);
				decimal_part = ((uint16_t)(mean_temp))%100;

				float temp_float = integer_part + ((float) decimal_part / 100);

				float err_prop = (float) temp_ref - temp_float;
				float err_int = err_int_old + (err_prop + err_prop_old) / 2;
				float err_der = err_prop_old - err_prop;

				PID_volt = BIAS_PID + (K_P * err_prop + K_I * (err_int * DELTA_T) + K_D * (err_der / DELTA_T));

				if(PID_volt > 3.0) PID_volt = 3;
				else if(PID_volt < 0) PID_volt = 0;

				Peltier_Start(PID_volt);

				err_prop_old = err_prop;
				err_int_old = err_int;

			}	// end of flag_fivesec

			// Send data
			if(flag_stream && flag_read_data) {

				BME_Data(&bme280_1);

				uint32_t temp1 = (GlobalBuffer[29] << 24
								 | GlobalBuffer[30] << 16
								 | GlobalBuffer[31] << 8
								 | GlobalBuffer[32]);

				HAL_Delay(10);

				BME_Data(&bme280_2);

				uint32_t temp2 = (GlobalBuffer[29] << 24
								 | GlobalBuffer[30] << 16
								 | GlobalBuffer[31] << 8
								 | GlobalBuffer[32]);

				if(temp1 > 500 && temp1 < 4000){
					flag_temp1 = 1;
				}
				if(temp2 > 500 && temp2 < 4000){
					flag_temp2 = 1;
				}

				if(flag_temp1 && flag_temp2){
					// average computation between the two BME280 sensors
					mean_temp = (temp1 + temp2) / 2;

					// Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp1 = 0;
					flag_temp2 = 0;
					flag_alarm_temp = 0;
				}
				else if(!flag_temp1 && flag_temp2){

					mean_temp = temp2;

					// Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp2 = 0;
					flag_alarm_temp = 0;
				}
				else if(flag_temp1 && !flag_temp2){

					mean_temp = temp1;

					//Data bundling
					HeatingBuffer[2] = ((uint8_t) (mean_temp >> 24) & 0xFF);
					HeatingBuffer[3] = ((uint8_t) (mean_temp >> 16) & 0xFF);
					HeatingBuffer[4] = ((uint8_t) (mean_temp >> 8) & 0xFF);
					HeatingBuffer[5] = ((uint8_t) (mean_temp) & 0xFF);

					flag_temp1 = 0;
					flag_alarm_temp = 0;
				}
				else{
					HeatingBuffer[2] = 0; // Most significant byte
					HeatingBuffer[3] = 0;
					HeatingBuffer[4] = 0;
					HeatingBuffer[5] = 0; // Least significant byte

					flag_alarm_temp = 1;
				}

				PID_raw = (uint32_t) (PID_volt * 100);

				HeatingBuffer[6] = ((uint8_t) (PID_raw >> 24) & 0xFF); // Most significant byte
				HeatingBuffer[7] = ((uint8_t) (PID_raw >> 16) & 0xFF);
				HeatingBuffer[8] = ((uint8_t) (PID_raw >> 8) & 0xFF);
				HeatingBuffer[9] = ((uint8_t) (PID_raw) & 0xFF);       // Least significant byte

				HAL_UART_Transmit_DMA(&huart1, (uint8_t*)HeatingBuffer, DATA_TEMP_SIZE);
				/*
				sprintf(log_buffer, "temp: %lu \n PID: %lu \r\n", mean_temp, PID_raw);
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*)log_buffer, strlen(log_buffer));
				*/

				while(!flag_uart_tx);
				flag_uart_tx = 0;
				HAL_Delay(2);

				// Trasmission completed, reset flags
				flag_read_bme  = 0;
				flag_read_data = 0;

			} // end data streaming

		}	// end of while state HEATING

		DAC_Init();
		Peltier_Init();
		HAL_TIM_Base_Stop_IT(&htim6);

	}	// end of if state HEATING

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 16;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = ENABLE;
  hadc1.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_256;
  hadc1.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_8;
  hadc1.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
  hadc1.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_11;
  sConfig.Rank = ADC_REGULAR_RANK_3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_12;
  sConfig.Rank = ADC_REGULAR_RANK_4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC1_Init(void)
{

  /* USER CODE BEGIN DAC1_Init 0 */

  /* USER CODE END DAC1_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC1_Init 1 */

  /* USER CODE END DAC1_Init 1 */

  /** DAC Initialization
  */
  hdac1.Instance = DAC1;
  if (HAL_DAC_Init(&hdac1) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_DISABLE;
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT2 config
  */
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC1_Init 2 */

  /* USER CODE END DAC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00920F2B;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 15999;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 999;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);
  /* DMA1_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);
  /* DMA2_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Channel5_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA2_Channel5_IRQn);
  /* DMA2_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Channel6_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA2_Channel6_IRQn);
  /* DMA2_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Channel7_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA2_Channel7_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8|GPIO_PIN_11|GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD3_Pin|GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pins : PC14 PC15 */
  GPIO_InitStruct.Pin = GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA8 PA11 PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_11|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LD3_Pin PB4 PB5 */
  GPIO_InitStruct.Pin = LD3_Pin|GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
