/*
 * BME280_Macros.h
 *
 *  Created on: Dec 10, 2024
 *      Author: veget
 */

#ifndef INC_BME280_MACROS_H_
	#define INC_BME280_MACROS_H_

	#include "main.h"
	#include "BME280_ErrorCodes.h"
    #include "BME280_I2C_Interface.h"
    #include "BME280_RegMap.h"

	/************]*********************************************/
    /*        Useful buffering macros and variables           */
    /**********************************************************/
    #define BME280_DEF_SETTING_SIZE             5
    #define BME280_DEF_SETTING_PACKET           1+BME280_DEF_SETTING_SIZE+1
    #define BME280_RX_SETTINGS_BYTES            3
    #define BME280_RX_NEW_SETTING_BYTE          1
    #define BME280_SETTINGS_PACKET              1+BME280_RX_NEW_SETTING_BYTE+1
    #define BME280_SET_ACTUAL_SETTINGS_HEADER   't'
    #define BME280_SET_ACTUAL_SETTINGS_TAIL     'T'
    #define BME280_ACTUAL_SETTINGS_HEADER       0xBB
    #define BME280_ACTUAL_SETTINGS_TAIL         0xB0
    #define BME280_SETTING_TAIL                 0xD0
    #define HUM_OVERSAMPLING_HEADER             0xD1
    #define TEMP_OVERSAMPLING_HEADER            0xD2
    #define PRESS_OVERSAMPLING_HEADER           0xD3
    #define SB_TIME_HEADER                      0xD4
    #define FILT_COEFF_HEADER                   0xD5

	/* Master/Slave control constants */
	#define I2C_Master_READ_XFER_MODE     (0x01u) /* Read */
	#define I2C_Master_WRITE_XFER_MODE    (0x00u) /* Write */
	#define I2C_Master_ACK_DATA           (0x01u) /* Send ACK */
	#define I2C_Master_NAK_DATA           (0x00u) /* Send NAK */
	#define I2C_Master_OVERFLOW_RETURN    (0xFFu) /* Send on bus in case of overflow */

	/* Master API returns */
    #define I2C_Master_MSTR_NO_ERROR          (0x00u) /* Function complete without error */
    #define I2C_Master_MSTR_BUS_BUSY          (0x01u) /* Bus is busy, process not started */
    #define I2C_Master_MSTR_NOT_READY         (0x02u) /* Master not Master on the bus or */

    extern uint8_t BME280_ActualSettings[BME280_DEF_SETTING_PACKET];
    extern uint8_t BME280_SettingsBuffer[BME280_SETTINGS_PACKET];

    extern volatile uint8_t flag_settings;             ///< Flag to send BME default settings to GUI
    extern volatile uint8_t flag_new_setting_ready;    ///< Flag to set new settings coming from GUI
    extern volatile uint8_t flag_hum_setting;          ///< Flag to set humidity oversampling
    extern volatile uint8_t flag_temp_setting;         ///< Flag to set temperature oversampling
    extern volatile uint8_t flag_press_setting;        ///< Flag to set pressure oversampling
    extern volatile uint8_t flag_sb_time_setting;      ///< Flag to set stanby time
    extern volatile uint8_t flag_filt_coeff;           ///< Flag to set filter coefficient


    /******************************************/
    /*              Macros                    */
    /******************************************/


    /**
	*   FLASH MEMORY
	*   Addresses in which was saved the defalut BME280 settings
	*   and where the new ones will be saved
	*/
    /*
	#ifndef FLASH_H_OSR
		#define FLASH_H_OSR    0x08020000
	#endif

	#ifndef FLASH_T_OSR
		#define FLASH_T_OSR    0x08020008
	#endif

	#ifndef FLASH_P_OSR
		#define FLASH_P_OSR    0x08020010
	#endif

	#ifndef FLASH_SB_TIME
		#define FLASH_SB_TIME  0x08020018
	#endif

	#ifndef FLASH_FILT
		#define FLASH_FILT     0x08020020
	#endif
    */

    /**
	*   WHO AM I value for the BME280 Sensor.
	*
	*   This is the value that should be returned when reading
	*   the #BME280_WHO_AM_I_REG_ADDR. It can be used to check:
	*   - if the device is working
	*   - the I2C communication
	*/
	#ifndef BME280_WHO_AM_I
		#define BME280_WHO_AM_I 0x60
	#endif

	/**
	*   Macro for pressure compensation selection
	*/
	#ifndef BME280_PRESS_COMP
		#define BME280_PRESS_COMP 1
	#endif

	/**
	*   Macro for temprature compensation selection
	*/
	#ifndef BME280_TEMP_COMP
		#define BME280_TEMP_COMP 1 << 1
	#endif

	/**
	*   Macro for humidity compensation selection
	*/
	#ifndef BME280_HUM_COMP
		#define BME280_HUM_COMP 1 << 2
	#endif

	/**
	*   Macro for compensation selection
	*
	*   This macro can be used to the compensation of the all
	*   (temperature, pressure, and humidity) data.
	*/
	#ifndef BME280_ALL_COMP
		#define BME280_ALL_COMP 0x07
	#endif

	/**
	*   Macro for status register check
	*/
	#ifndef BM280_STATUS_IM_UPDATE
		#define BME280_STATUS_IM_UPDATE 0x01
	#endif

	/**
	*   I2C Address of the first sensor.
	*/
	#ifndef BME280_1_I2C_ADDRESS
		#define BME280_1_I2C_ADDRESS 0xEC  // BME280 I2C address (7-bit 0x76 shifted left for STM HAL)
	#endif

    /**
	*   I2C Address of the second sensor.
	*/
	#ifndef BME280_2_I2C_ADDRESS
		#define BME280_2_I2C_ADDRESS 0xEE  // BME280 I2C address (7-bit 0x77 shifted left for STM HAL)
	#endif

	/**
	*   Byte to write on the reset register.
	*/
	#ifndef BME280_RESET_COMMAND
		#define BME280_RESET_COMMAND 0xB6
	#endif

	/**
	*   Device sleep mode bit settings.
	*/
	#ifndef BME280_SLEEP_MODE
		#define BME280_SLEEP_MODE 0x00
	#endif

	/**
	*   Device force mode bit settings.
	*/
	#ifndef BME280_FORCED_MODE
		#define BME280_FORCED_MODE 0x01
	#endif

	/**
	*   Device normal mode bit settings.
	*/
	#ifndef BME280_NORMAL_MODE
		#define BME280_NORMAL_MODE 0x03
	#endif

	/**
	*   Number of registers for temperature and pressure calibration data.
	*/
	#ifndef BME280_TEMP_PRESS_CALIB_DATA_LEN
		#define BME280_TEMP_PRESS_CALIB_DATA_LEN 26
	#endif

	/**
	*   Number of registers for humidity calibration data.
	*/
	#ifndef BME280_HUMIDITY_CALIB_DATA_LEN
		#define BME280_HUMIDITY_CALIB_DATA_LEN 7
	#endif

	/**
	*   Number of registers with pressure, temperature, and humidity data.
	*/
	#ifndef BME280_P_T_H_DATA_LEN
		#define BME280_P_T_H_DATA_LEN 8
	#endif

	/**
	*   \brief Macro to concatenate bytes together.
	*/
	#ifndef BME280_CONCAT_BYTES
		#define BME280_CONCAT_BYTES(msb, lsb)   (((uint16_t) msb << 8) | ((uint16_t) lsb))
	#endif

#endif /* INC_BME280_MACROS_H_ */
