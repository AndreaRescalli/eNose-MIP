import pandas as pd

import os

import csv

from datetime import datetime

from loguru import logger

import serial_workers as wrk



############
#  MACROS  #
############
"""!
@brief If the user want to export or not.
"""
EXPORT = False



##################
#  DICTIONARIES  #
##################
"""!
@brief Dict storing PSoC resistance data.
"""
PSoC_res_dict = {
    'Reference S1': [],
    'Sense S1': [],
    'Reference S2': [],
    'Sense S2': [],
    'Temperature': [],
    'Pressure': [],
    'Humidity': [],
    'PID Voltage': [],
    'Heating Temp': [],
    'Heating PID': []
}



# Global
"""!
@brief Global variable containing .csv identifier.
"""
id = ''
csv_file = None

def initialize_csv_file():
    """!
    @brief Initialize the CSV file for continuous export.
    """
    global csv_file
    if EXPORT:
        if not os.path.exists("Data"):
            os.mkdir("Data")
        
        file_name = datetime.now().strftime("%d-%m-%Y_%H-%M-%S")+'_'+id+'_'+'ST-res'
        path = os.path.join('Data', file_name+'.csv')

        sample_rate = str(wrk.PSOC_RES_SAMPLE_RATE)
        csv_file = open(path, 'w', newline='')
        csv_writer = csv.writer(csv_file)

        csv_file.write('#Identifier: '+id+'\n')
        csv_file.write('#Sample rate: '+sample_rate+' Hz\n')
        csv_file.write('#Units: Ohm'+'\n')
        csv_file.write('\n')
        
        csv_writer.writerow(['Reference S1', 'Sense S1', 'Reference S2', 'Sense S2', 'Pressure', 'Temperature', 'Humidity', 'PID Voltage', 'Heating Temp', 'Heating PID'])
        logger.info("CSV file initialized for continuous export")


def append_to_csv_file(data):
    """!
    @brief Append data to the CSV file.
    """
    global csv_file
    if EXPORT and csv_file:
        csv_writer = csv.writer(csv_file)
        csv_writer.writerow(data)
        #logger.info("Data appended to CSV file")

def close_csv_file():
    """!
    @brief Close the CSV file.
    """
    global csv_file
    if csv_file:
        csv_file.close()
        csv_file = None
        logger.info("CSV file closed")
        logger.info("ST resistance data exported into csv")
