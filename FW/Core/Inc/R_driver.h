/*
 * R_driver.h
 *
 *  Created on: Dec 6, 2024
 *      Author: veget
 */

#ifndef INC_R_DRIVER_H_
	#define INC_R_DRIVER_H_

	// =============================================
    //                   INCLUDES
    // =============================================

    #include "main.h"
	#include "Interrupts.h"

	// =============================================
    //                  ADC MACROS
    // =============================================

	/**
    *   \brief MUX disable command.
    */
	#define MUX_OFF				0

	/**
    *   \brief MUX enable command.
    */
	#define MUX_ON				1

	/**
    *   \brief MUX enable pin.
    */
	#define PIN_ENABLE_MUX    GPIOA, GPIO_PIN_8

    /**
    *   \brief MUX channel for reference resistor of 10k.
    */
    #define CH_10k            0b11

    /**
    *   \brief MUX channel for reference resistor of 4k7.
    */
    #define CH_4k7            0b10

    /**
    *   \brief ADC channel for measuring voltage across reference resistor of S1.
    */
    #define REF_CH_S1           0

	/**
    *   \brief ADC channel for measuring voltage across sense resistor of S1.
    */
    #define SENSE_CH_S1         1

	/**
    *   \brief ADC channel for measuring voltage across reference resistor of S2.
    */
    #define REF_CH_S2           2

	/**
    *   \brief ADC channel for measuring voltage across sense resistor of S2.
    */
    #define SENSE_CH_S2         3

	/**
    *   \brief ADC full scale range in bit (= 12 bit).
    */
	#define ADC_FS_BIT			4095

	/**
    *   \brief ADC full scale range in volt.
    */
	#define ADC_FS_VOLT			3.3

	/**
    *   \brief Maximum voltage across sensing resistor.
    */
	#define MAX_VSENSE			2.3

	/**
    *   \brief Lower threshold to consider a change in the reference resistor.
    */
	#define THRES_LOW 0.3

	/**
    *   \brief Higher threshold to consider a change in the reference resistor.
    */
	#define THRES_HIGH 0.9

	/**
    *   \brief Number of voltages read by ADC in the unique operation through DMA (reference and sensing for both S1 and S2).
    */
	#define PARAMETERS 			4

	/**
    *   \brief Number of measures done on each sensor to provide a more precise value by evaluating their mean.
    */
	#define MEASURES 			10


	// =============================================
    //                  DAC MACROS
    // =============================================

	/**
    *   \brief Value of output DAC voltage when it is off
    */
    #define DAC_OFF 			0

    /**
    *   \brief Value of output DAC voltage when it is on
    */
    #define DAC_ON 				1 	// mid range --> 1V


	// =============================================
    //               AUXILIARY MACROS
    // =============================================

	/**
    *   \brief Reference value for the sensor S1.
    */
	#define SENSE_1				1

	/**
    *   \brief Reference value for the sensor S2.
    */
	#define SENSE_2				2

    /**
    *   \brief Ohm value of the reference resistor 10k.
    */
    #define REF_10k 			10000

	/**
    *   \brief Ohm value of the reference resistor 4k7.
    */
    #define REF_4k7 			4700


	// =============================================
    //               	  GLOBALS
    // =============================================

	extern uint16_t dac_value;

	extern int16_t ADC_values[PARAMETERS];

	extern uint8_t mux_res;

	extern uint8_t mux_S1;

	extern uint8_t mux_S2;

	extern float Vsense;

	extern int16_t Vmeasured[PARAMETERS];

	extern int16_t Voffset[PARAMETERS];

	extern uint16_t R_ref_S1;

	extern uint16_t R_ref_S2;

	extern int16_t Vref_S1;

	extern int16_t Vsense_S1;

	extern int16_t Vref_S2;

	extern int16_t Vsense_S2;

	extern DAC_HandleTypeDef hdac1;

	extern ADC_HandleTypeDef hadc1;


	// =============================================
    //                   FUNCTIONS
    // =============================================

	/**
	 * \brief This function is used to reset the DAC channel for the resistance measurement to 0V.
	 */
	void DAC_Init();

    /**
     * \brief This function compute voltage Vsense and Voffset across all resistors.
     *
     * \param[in] DAC_set value = Value of the DAC for both S1 and S2 circuits.
     *      Possible values are:
     *          - #DAC_OFF --> compute Voffset
     *          - #DAC_ON --> compute Vsense
     * \return Voltage across all resistors (reference and sense of both S1 and S2)
    */
    uint16_t measure_Voltage(uint8_t DAC_setvalue);

    /**
      * \brief This function update the value of the selectors of the MUX to choose the right reference resistance and also update the R_ref variable.
      *
      * \param[in]
      * MUX_select_S1 = configuration of the selectors for sensor S1.
      *      Possible values are:
      *          - #CH_10k
      *          - #CH_4k7
      * MUX_select_S2 = configuration of the selectors for sensor S2.
      *      Possible values are:
      *          - #CH_10k
      *          - #CH_4k7
     */
    void update_mux_res(uint8_t MUX_select_S1, uint8_t MUX_select_S2);

    /**
	  * \brief This function evaluate if the voltage across the sensing resistances S1 and S2 is in the optimal range of the ADC.
	  *
	  * \param[in] Voltage_sense = sensing voltage across S1 or S2 based on what we are reading from ADC.
	  *      Possible values are:
	  *          - #Vsense
	 */
    void mux_resistance(float Voltage_sense);

    /**
	  * \brief This function read the sensor voltage from S1 or S2 and then call "mux_resistance" function.
	  *
	  * \param[in] SENSOR = define which sensor we are considering to evaluate its voltage and adapt its reference resistor.
	  *      Possible values are:
	  *          - #S1
	  *          - #S2
	 */
    void optimize_mux_res(uint8_t SENSOR);

#endif /* INC_R_DRIVER_H_ */
