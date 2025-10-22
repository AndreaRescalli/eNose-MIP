/*
 * R_driver.c
 *
 *  Created on: Dec 6, 2024
 *      Author: veget
 */


// =============================================
//                   INCLUDES
// =============================================

#include "R_driver.h"


// =============================================
//               	  GLOBALS
// =============================================

uint16_t dac_value = DAC_OFF;

int16_t ADC_values[PARAMETERS];

uint8_t mux_res = CH_10k;

uint8_t mux_S1 = CH_10k;

uint8_t mux_S2 = CH_10k;

float Vsense;

int16_t Vmeasured[PARAMETERS];

int16_t Voffset[PARAMETERS];

uint16_t R_ref_S1 = REF_10k;

uint16_t R_ref_S2 = REF_10k;


/**
 * \brief This function is used to reset the DAC channel for the resistance measurement to 0V.
 */
void DAC_Init(){

	// initialize the DAC for the resistance measurement at 0V
	HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DAC_OFF);
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);

}

/**
 * \brief This function compute voltage Vsense and Voffset across all resistors.
 *
 * \param[in] DAC_set value = Value of the DAC for both S1 and S2 circuits.
 *      Possible values are:
 *          - #DAC_OFF --> compute Voffset
 *          - #DAC_ON --> compute Vsense
 * \return Voltage across all resistors (reference and sense of both S1 and S2)
*/
uint16_t measure_Voltage(uint8_t DAC_setvalue){

	// Ensure the DAC voltage output is set to the predefined voltage given in the input of this function
	if(DAC_setvalue == DAC_OFF){
		HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DAC_setvalue);
		HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
	}
	else{
		dac_value = DAC_setvalue * ADC_FS_BIT /(float) ADC_FS_VOLT; // max value of the DAC output is 3,3V = VDDA
		HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, dac_value);
		HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
	}

	HAL_Delay(2); //code transition between the lowest input code and the highest input code when DAC1_OUTx reaches final value ±1LSB is equal to 18ms

	// Compute voltage
	HAL_ADC_Start_DMA(&hadc1, (uint32_t *)ADC_values, PARAMETERS); // code initialization, we start the ADC conversion
	while(!flag_adc);

	flag_adc = 0;

	DAC_Init();

	//return ADC_values;
	return 1;

} // end measure_Voltage



/**
 * \brief This function update the value of the selectors of the MUX to choose the right reference resistance and also update the R_ref variable.
 *
 * \param[in] MUX_select = combination of the selectors.
 *      Possible values are:
 *          - #CH_10k
 *          - #CH_4k7
*/
void update_mux_res(uint8_t MUX_select_S1, uint8_t MUX_select_S2){

	HAL_GPIO_WritePin(PIN_ENABLE_MUX, MUX_OFF);

	switch(MUX_select_S1){ //mux selector A0 -> PB5
		case 2:
		  R_ref_S1 = REF_4k7;
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, 1);
		break;

		case 3:
		  R_ref_S1 = REF_10k;
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, 0);
		break;

		default:
		  mux_res = CH_10k;
		  R_ref_S1 = REF_10k;
		break;
	}

	switch(MUX_select_S2){ //mux selector A0 -> PA11
		case 2:
		  R_ref_S2 = REF_4k7;
		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, 1);
		break;

		case 3:
		  R_ref_S2 = REF_10k;
		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, 0);
		break;

		default:
		  mux_res = CH_10k;
		  R_ref_S2 = REF_10k;
		break;
	}

	HAL_Delay(10);

	HAL_GPIO_WritePin(PIN_ENABLE_MUX, MUX_ON);

}	// end update_mux_res


/**
 * \brief This function evaluate if the voltage across the sensing resistances S1 and S2 is in the optimal range of the ADC.
 *
 * \param[in] Voltage_sense = sensing voltage across S1 or S2 based on what we are reading from ADC.
 *      Possible values are:
 *          - #Vsense
*/
void mux_resistance(float Voltage_sense){

	if (Voltage_sense >= THRES_HIGH *(float) (ADC_FS_BIT * MAX_VSENSE / ADC_FS_VOLT)){ // the voltage across the load is limited by the max voltage readable by ADC and not by saturation of the opamp output
		if(mux_res < 3) mux_res ++;
	}
	else if(Voltage_sense <= THRES_LOW *(float) (ADC_FS_BIT * MAX_VSENSE / ADC_FS_VOLT)){
		if(mux_res > 0) mux_res --;
	}

}	// end mux_resistance


/**
 * \brief This function read the sensor voltage from S1 or S2 and then call "mux_resistance" function.
 *
 * \param[in] SENSOR = define which sensor we are considering to evaluate its voltage and adapt its reference resistor.
 *      Possible values are:
 *          - #S1
 *          - #S2
 */
void optimize_mux_res(uint8_t SENSOR){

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

	if(SENSOR == SENSE_1){
		mux_res = mux_S1;
		Vsense = (Vmeasured[SENSE_CH_S1] - Voffset[SENSE_CH_S1]) - (Vmeasured[REF_CH_S1] - Voffset[REF_CH_S1]);
	}
	else if(SENSOR == SENSE_2){
		mux_res = mux_S2;
		Vsense = (Vmeasured[SENSE_CH_S2] - Voffset[SENSE_CH_S2]) - (Vmeasured[REF_CH_S2] - Voffset[REF_CH_S2]);
	}

	mux_resistance(Vsense);

}	// end optimize_mux_res












