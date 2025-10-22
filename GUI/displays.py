from loguru import logger

from PyQt5.QtWidgets import (
    QDialog,
    QDialogButtonBox,
    QVBoxLayout,
    QHBoxLayout,
    QLabel,
    QTextEdit,
    QPushButton,
    QCheckBox,
    QLineEdit,
)
from PyQt5 import QtCore
from PyQt5.QtCore import pyqtSlot
from PyQt5.QtCore import QTimer, QTime

import serial_workers as wrk

"""!
@brief Macro to avoid emission of append_signal.

This ensures not to access some deleted objects when trying to display
logs on window, if the user has closed the application.
N.B: This has to be global or it will not work [probably due to multi-threading].
"""
KILL = False



##################
# LOGGER SIGNALS #
##################
class LoggerSignals(QtCore.QObject):
    """!
    @brief Class that defines the signals available to the logger display class.

    Available signals (with respective inputs) are:
        - append_signal:
            str --> text to be displayed
    """
    append_signal = QtCore.pyqtSignal(str)



########################
# LOGGER DISPLAY CLASS #
########################
class LoggerDisplay(QtCore.QObject):
    """!
    @brief Class that is in charge of displaying logger messages on GUI.

    N.B: Has to be a QObject since a simple QTextEdit cannot work with 
    multiple threads (and the logger is active in multiple threads).
    {QObject::connect: Cannot queue arguments of type 'QTextCursor'
    (Make sure 'QTextCursor' is registered using qRegisterMetaType().) 
    would be displayed on terminal otherwise}.
    """
    def __init__(self):
        """!
        @brief Init LoggerDisplay.
        """
        super(QtCore.QObject, self).__init__()

        self.signals = LoggerSignals()

        self.txt_window = QTextEdit()
        self.txt_window.setReadOnly(True)
        logger.add(
            self.appendMessage, 
            format="{time:DD-MM-YYYY HH:mm:ss} | {level} | {name} | {message}"
        )


    def appendMessage(self, text):
        """!
        @brief Send signal to MainWindow for updating the display.

        Using signals is necessary when working with multiple threads (and
        the logger is active in multiple threads).
        """
        global KILL
        if not KILL:
            self.signals.append_signal.emit(text)

##########################
# HYDRAULIC SYSTEM CLASS #
##########################
class HydroSysDialog(QDialog):
    """!
    @brief Display hydraulic system configurations.
    """
    def __init__(self, read_worker, initial_state, parent=None):
        """!
        @brief Init HydroSysDialog.
        """
        super().__init__(parent)

        self.read_worker = read_worker  # Store the read_worker attribute

        self.setWindowTitle("Hydraulic System Configuration") 

        # Info label
        self.label = QLabel("Set the hydraulic system configuration. Check the box to turn on the pump and valve, uncheck to turn off.\r\nClick 'OK' to confirm and set, 'Cancel' to quit")

        QBtn = QDialogButtonBox.Ok | QDialogButtonBox.Cancel
        self.buttonBox = QDialogButtonBox(QBtn)
        self.buttonBox.accepted.connect(self.send_hydro_config)
        self.buttonBox.rejected.connect(self.reject)

        # Example checkboxes to configure the hydraulic system
        self.input_checkbox = QCheckBox("Pump and valve IN")
        self.output_checkbox = QCheckBox("Pump and valve OUT")

        # Initialize checkboxes based on the initial state
        self.input_checkbox.setChecked(initial_state.get('input_hydro', False))
        self.output_checkbox.setChecked(initial_state.get('output_hydro', False))

        # Connect state changes to update the hydraulic system state
        self.input_checkbox.stateChanged.connect(self.update_hydro_system_state)
        self.output_checkbox.stateChanged.connect(self.update_hydro_system_state)

        self.hlay = QHBoxLayout()
        self.hlay.addWidget(self.input_checkbox)
        self.hlay.addWidget(self.output_checkbox)
        self.layout = QVBoxLayout()
        self.layout.addWidget(self.label)
        self.layout.addLayout(self.hlay)
        self.layout.addWidget(self.buttonBox)
        self.setLayout(self.layout)

        # Initialize the state of the hydraulic system
        self.hydro_system_state = {
            'input_hydro': False,
            'output_hydro': False,
        }
    
    def update_hydro_system_state(self):
        """!
        @brief Update the state of the hydraulic system based on user input.
        """
        self.hydro_system_state['input_hydro'] = self.input_checkbox.isChecked()
        self.hydro_system_state['output_hydro'] = self.output_checkbox.isChecked()

    def get_hydro_system_state(self):
        """!
        @brief Return the state of the hydraulic system.
        """
        return self.hydro_system_state

    def send_hydro_config(self):
        """!
        @brief Set hydraulic configuration.
        """
        if self.input_checkbox.isChecked():
            if self.output_checkbox.isChecked():
                self.read_worker.send(wrk.OPEN_INPUT_OPEN_OUTPUT_HYDRO_CMD)
                logger.info("Hydraulic system set to: Input and Output Electrovalve and Pump open")
            else:
                self.read_worker.send(wrk.CLOSE_INPUT_OPEN_OUTPUT_HYDRO_CMD)
                logger.info("Hydraulic system set to: Input Electrovalve and Pump open, Output Electrovalve and Pump closed")
        else:
            if self.output_checkbox.isChecked():
                self.read_worker.send(wrk.OPEN_INPUT_CLOSE_OUTPUT_HYDRO_CMD)
                logger.info("Hydraulic system set to: Input Electrovalve and Pump closed, Output Electrovalve and Pump open")
            else:
                self.read_worker.send(wrk.CLOSE_INPUT_CLOSE_OUTPUT_HYDRO_CMD)
                logger.info("Hydraulic system set to: Input and Output Electrovalve and Pump closed")

        self.accept()

#############################
# TEMPERATURE HEATING CLASS #
#############################
class HeatTempDialog(QDialog):
    """!
    @brief Display reference temperature and real one during heating process.
    """
    def __init__(self, read_worker, parent=None):
        """!
        @brief Init HeatTempDialog.
        """
        super().__init__(parent)

        self.read_worker = read_worker  # Store the read_worker attribute

        self.setWindowTitle("Heating Process is ongoing...") 

        # Info label
        self.label = QLabel("Wait for the temperature to reach the reference value")

        # reference temperature value
        self.ref_temp_value = QLineEdit()
        self.ref_temp_value.setFixedWidth(60)
        self.ref_temp_value.setDisabled(True)

        # current temperature value
        self.current_temp_value = QLineEdit()
        self.current_temp_value.setFixedWidth(60)
        self.current_temp_value.setDisabled(True)

        # pid voltage value
        self.pid_voltage_value = QLineEdit()
        self.pid_voltage_value.setFixedWidth(60)
        self.pid_voltage_value.setDisabled(True)

        # Timer label
        self.timer_label = QLabel("Elapsed Time: 00:00:00")
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.update_timer)
        self.start_time = QTime()

        self.layout = QVBoxLayout()
        self.layout.addWidget(self.label)
        self.hlay = QHBoxLayout()
        self.hlay.addWidget(QLabel("Reference temperature"))
        self.hlay.addWidget(self.ref_temp_value)
        self.hlay.addWidget(QLabel("Current temperature"))
        self.hlay.addWidget(self.current_temp_value)
        self.hlay.addWidget(QLabel("PID voltage"))
        self.hlay.addWidget(self.pid_voltage_value)
        self.layout.addLayout(self.hlay)
        self.layout.addWidget(self.timer_label)
        self.setLayout(self.layout)

    def start_timer(self):
        """!
        @brief Start the timer.
        """
        self.start_time = QTime.currentTime()
        self.timer.start(1000)  # Update every second

    def stop_timer(self):
        """!
        @brief Stop the timer.
        """
        self.timer.stop()

    def update_timer(self):
        """!
        @brief Update the timer label with the elapsed time.
        """
        elapsed_time = self.start_time.secsTo(QTime.currentTime())
        self.timer_label.setText(f"Elapsed Time: {QTime(0, 0).addSecs(elapsed_time).toString('hh:mm:ss')}")


    @pyqtSlot(list)
    def update_temperatures(self, temperatures):
        """!
        @brief Update the temperature values in the dialog.
        """
        ref_temp, current_temp, pid_voltage = temperatures

        self.ref_temp_value.setText(f"{ref_temp:.2f}")

        if current_temp < 1:
            self.current_temp_value.setText("NA")
        else:
            self.current_temp_value.setText(f"{current_temp:.2f}")
        
        self.pid_voltage_value.setText(f"{pid_voltage:.2f}")

        # Check if the heating process is done
        if current_temp >= ref_temp:
            self.label.setText("HEATING PROCESS DONE")
            self.stop_timer()