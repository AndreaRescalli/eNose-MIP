import sys
import time
import os

from datetime import datetime

from logging import DEBUG
from loguru import logger

from PyQt5 import QtCore, QtGui
from PyQt5.QtCore import pyqtSignal
from PyQt5.QtWidgets import (
    QAction,
    QApplication,
    QLabel,
    QMainWindow,
    QStatusBar,
    QToolBar,
    QProgressBar,
    QComboBox,
    QLineEdit,
    QPushButton,
    QVBoxLayout,
    QHBoxLayout,
    QWidget,
    QMessageBox,
    QCheckBox,
    QDesktopWidget
)

import serial_workers as wrk
import tab_graph as grp
import displays
import csv_exporter

#################
# LOGGER CONFIG #
#################
logger.configure(handlers=[{"sink": sys.stderr, "level": "WARNING"}]) # avoids printing all but warnings and higher on terminal
file_name = datetime.now().strftime("%d-%m-%Y_%H-%M-%S")
logger.add(
    os.path.join('Logs',file_name+'.log'), 
    format="{time:DD-MM-YYYY HH:mm:ss:SSS} | {level} | {name} | {line} | {message}", 
    level=DEBUG,
    backtrace=True, 
    enqueue=True,
    rotation="5 MB", 
    retention="2 days"
)


###############
# MAIN WINDOW #
###############
class MainWindow(QMainWindow):
    def __init__(self):
        """!
        @brief Init MainWindow.
        """

        super(MainWindow, self).__init__()
        
        # title and geometry
        self.setWindowTitle("GUI")
        width = 1000
        height = 600
        self.setMinimumSize(width, height)

        # create thread handler
        self.threadpool = QtCore.QThreadPool()

        # define workers
        self.bar_worker = wrk.BarWorker()
        self.scan_worker = wrk.ScanWorker()
        self.read_worker = wrk.ReadWorker(None)

        self.serialscan()
        self.initUI()

        self.hydro_system_state = {
            'input_hydro': False,
            'output_hydro' : False
        }

    #####################
    # GRAPHIC INTERFACE #
    #####################
    def initUI(self):
        """!
        @brief Set up the graphical interface structure.
        """
        # status bar
        self.status_bar = QStatusBar(self)
        self.setStatusBar(self.status_bar)
        self.status_label = QLabel("Searching for target device...")
        self.progress_bar = QProgressBar()
        self.status_bar.addWidget(self.status_label,1)
        self.status_bar.addWidget(self.progress_bar,1)

        # menu
        menu = self.menuBar()
        self.file_menu = menu.addMenu("&File")
        #self.option_menu = menu.addMenu("&Options")

        # toolbar
            # File toolbar
        self.file_toolbar = QToolBar("File toolbar")
                # cannot be moved
        self.file_toolbar.setMovable(False)
        self.file_toolbar.setFloatable(False)
                # cannot be hidden
        self.file_toolbar.toggleViewAction().setEnabled(False)
        self.file_toolbar.setIconSize(QtCore.QSize(16, 16))
        self.addToolBar(self.file_toolbar)
                # ID for csv file
        self.file_toolbar.addSeparator()
        self.file_toolbar.addWidget(QLabel("CSV ID: "))
        self.id_txt = QLineEdit(
            maxLength=10,
            textEdited=self.change_csv_id
        )
        self.id_txt.setFixedWidth(100)
        self.id_txt.setPlaceholderText("max 10 char")
        self.file_toolbar.addWidget(self.id_txt)
                # Icon for data export to csv
        self.file_toolbar.addSeparator()
        self.csv_export_icon = QAction(QtGui.QIcon('Icons/script-excel.png'), "Export .csv")
        self.csv_export_icon.setCheckable(True)
        self.csv_export_icon.triggered.connect(self.doExportcsv)
        self.csv_export_icon.setShortcut(QtGui.QKeySequence("Ctrl+e"))
        self.file_toolbar.addAction(self.csv_export_icon)
        #self.file_toolbar.addSeparator()
        #self.file_menu.addAction(self.csv_export_icon)

        # S1 configuration
        self.file_toolbar.addSeparator()
        self.file_toolbar.addWidget(QLabel("S1:"))
        # S1 checkboxes
        self.s1_10k_checkbox = QCheckBox("10k")
        self.s1_4_7k_checkbox = QCheckBox("4.7k")
        self.file_toolbar.addWidget(self.s1_10k_checkbox)
        self.file_toolbar.addWidget(self.s1_4_7k_checkbox)
        # Connect signals for S1 checkboxes
        self.s1_10k_checkbox.stateChanged.connect(lambda state: self.handle_checkbox_state(self.s1_10k_checkbox, self.s1_4_7k_checkbox))
        self.s1_10k_checkbox.stateChanged.connect(self.send_serial_based_on_configuration)
        self.s1_4_7k_checkbox.stateChanged.connect(lambda state: self.handle_checkbox_state(self.s1_4_7k_checkbox, self.s1_10k_checkbox))
        self.s1_4_7k_checkbox.stateChanged.connect(self.send_serial_based_on_configuration)
    
        # Vertical line separator
        self.file_toolbar.addSeparator()
        # S2 configuration
        self.file_toolbar.addWidget(QLabel("S2:"))
        # S2 checkboxes
        self.s2_10k_checkbox = QCheckBox("10k")
        self.s2_4_7k_checkbox = QCheckBox("4.7k")
        self.file_toolbar.addWidget(self.s2_10k_checkbox)
        self.file_toolbar.addWidget(self.s2_4_7k_checkbox)
        # Connect signals for S2 checkboxes
        self.s2_10k_checkbox.stateChanged.connect(lambda state: self.handle_checkbox_state(self.s2_10k_checkbox, self.s2_4_7k_checkbox))
        self.s2_10k_checkbox.stateChanged.connect(self.send_serial_based_on_configuration)
        self.s2_4_7k_checkbox.stateChanged.connect(lambda state: self.handle_checkbox_state(self.s2_4_7k_checkbox, self.s2_10k_checkbox))
        self.s2_4_7k_checkbox.stateChanged.connect(self.send_serial_based_on_configuration)# Vertical line separator
        # Disable checkboxes initially
        self.s1_10k_checkbox.setDisabled(True)
        self.s1_4_7k_checkbox.setDisabled(True)
        self.s2_10k_checkbox.setDisabled(True)
        self.s2_4_7k_checkbox.setDisabled(True)

        # Graph's tab panel
        self.graph_tab = grp.MyTabWidget()
        self.graph_tab.setDisabled(True)
            # button to start R measurement with PSoC readout circuit
        self.res_stream_btn = QPushButton(
            text="START MEASUREMENT",
            checkable=True,
            toggled=self.ST_res_measure_start
        )
        self.res_stream_btn.setDisabled(True)
            # button to stop any data streaming
        self.stop_stream_btn = QPushButton(
            text="STOP MEASUREMENT",
            checkable=True,
            toggled=self.stop_data_stream
        )
        self.stop_stream_btn.setDisabled(True)
        
            # button to send hydraulic system configuration to the microcontroller
        self.manage_hydro_btn = QPushButton(
            text="SET HYDRAULICS",
            checkable=True,
            toggled=self.manage_hydro_ev_pump
        )
        self.manage_hydro_btn.setDisabled(True)

            # button to increase the reference temperature
        self.increase_temp_btn = QPushButton(
            text="TEMP +1 °C",
            checkable=True,
            toggled=self.increase_ref_temp
        )
        self.increase_temp_btn.setDisabled(True)

            # button to decrease the reference temperature
        self.decrease_temp_btn = QPushButton(
            text="TEMP -1 °C",
            checkable=True,
            toggled=self.decrease_ref_temp
        )
        self.decrease_temp_btn.setDisabled(True)

        self.start_heating_btn = QPushButton(
            text="START HEATING",
            checkable=True,
            toggled=self.send_heating_cmd
        )
        self.start_heating_btn.setDisabled(True)

            # reference temperature value
        self.temp_value = QLineEdit()
        self.temp_value.setFixedWidth(60)
        self.temp_value.setDisabled(True) 

            # user line
        self.clear_btn = QPushButton(
            text="Clear",
            clicked=self.graph_tab.output_window.clear
        )
        self.clear_btn.setDisabled(True)

        # logger display
        self.logger_interface = displays.LoggerDisplay()
        self.logger_interface.signals.append_signal.connect(self.update_log_window)
        self.logger_txt = displays.LoggerDisplay().txt_window
        
        # layout
        streaming_hlay = QHBoxLayout()
        streaming_hlay.addWidget(self.res_stream_btn)
        streaming_hlay.addWidget(self.stop_stream_btn)
        hydraulic_hlay = QHBoxLayout()
        hydraulic_hlay.addWidget(self.manage_hydro_btn)
        temperature_hlay = QHBoxLayout()
        temperature_hlay.addWidget(self.decrease_temp_btn)
        temperature_hlay.addWidget(self.increase_temp_btn)
        temperature_hlay.addWidget(self.start_heating_btn)
        temperature_hlay.addWidget(self.temp_value)
        serial_port_hlay = QVBoxLayout()
        serial_port_hlay.addWidget(self.clear_btn)
        serial_port_hlay.addWidget(self.conn_btn,1)
        serial_port_hlay.addWidget(self.com_list_widget)
        logger_and_serial = QHBoxLayout()
        logger_and_serial.addWidget(self.logger_txt,6)
        logger_and_serial.addLayout(serial_port_hlay,1)
        vlay = QVBoxLayout()
        vlay.addLayout(streaming_hlay)
        vlay.addLayout(hydraulic_hlay)
        vlay.addLayout(temperature_hlay)
        vlay.addWidget(self.graph_tab,10)
        vlay.addLayout(logger_and_serial,2)
        widget = QWidget()
        widget.setLayout(vlay)
        self.setCentralWidget(widget)

    ####################
    # SERIAL INTERFACE #
    ####################
    def serialscan(self):
        """!
        @brief Automatic connection with target device.

        This function scans all the available ports with a Cypress device
        connected to them, then searches across them for the target device.
        If found, the GUI connects to it, otherwise an error will be generated.
        """
        # create the combo box to host port list
        self.port_text = ""
        self.com_list_widget = QComboBox()
        self.com_list_widget.currentTextChanged.connect(self.port_changed)
        
        # create the connection button
        self.conn_btn = QPushButton(
            text=("Connect to port {}".format(self.port_text)), 
            checkable=True,
            toggled=self.on_toggled
        )
        if not wrk.CONNECTION_STATUS:
            self.com_list_widget.setDisabled(True)
            self.conn_btn.setDisabled(True)

        # setup scan worker (already defined)
        self.scan_worker.signals.error.connect(self.scanworker_error)
        self.scan_worker.signals.device.connect(self.update_port_list)
        # execute the worker
        self.threadpool.start(self.scan_worker)

        # setup progress bar worker (already defined)
        self.bar_worker.signals.progress.connect(self.update_progress)
        self.bar_worker.signals.finished.connect(self.check_progress)
        # execute the worker
        self.threadpool.start(self.bar_worker)


    @QtCore.pyqtSlot(bool)
    def on_toggled(self, checked):
        """!
        @brief Allow connection and disconnection from selected serial port.
        """
        if checked:
            # setup reading worker
            self.read_worker = wrk.ReadWorker(self.port_text) # needs to be re defined
            self.read_worker.is_streaming = True
            self.read_worker.signals.data.connect(self.handle_data)
            self.read_worker.signals.status.connect(self.check_serialport_status)
            # execute the worker
            self.threadpool.start(self.read_worker)
        else:
            # stop streaming
            self.read_worker.is_streaming = False
            # kill thread
            self.read_worker.is_killed = True
            # disable all the widgets
            self.com_list_widget.setDisabled(False) # enable the possibility to change port
            self.res_stream_btn.setDisabled(True)
            self.stop_stream_btn.setChecked(False)
            self.stop_stream_btn.setDisabled(True)
            self.manage_hydro_btn.setDisabled(True)
            self.increase_temp_btn.setDisabled(True)
            self.decrease_temp_btn.setDisabled(True)
            self.start_heating_btn.setChecked(False)
            self.start_heating_btn.setDisabled(True)
            self.clear_btn.setDisabled(True)
            self.graph_tab.setDisabled(True)
            self.conn_btn.setText(
                "Connect to port {}".format(self.port_text)
            )

    @QtCore.pyqtSlot(bool)
    def ST_res_measure_start(self, checked):
        """!
        @brief Start resistance measurement using ST readout circuit.
        """
        if checked:
            
            csv_exporter.initialize_csv_file()

            self.read_worker.send(wrk.PSOC_RES_CMD)
            logger.info("ST resistance measurement started")
            self.stop_stream_btn.setChecked(False)
            self.manage_hydro_btn.setDisabled(True)
            self.increase_temp_btn.setDisabled(True)
            self.decrease_temp_btn.setDisabled(True)
            self.start_heating_btn.setDisabled(True)
             # Disable checkboxes during measurement
            self.s1_10k_checkbox.setDisabled(True)
            self.s1_4_7k_checkbox.setDisabled(True)
            self.s2_10k_checkbox.setDisabled(True)
            self.s2_4_7k_checkbox.setDisabled(True)


    @QtCore.pyqtSlot(bool)
    def stop_data_stream(self, checked):
        """!
        @brief Stop measurement and export data to csv file.

        N.B: This function does NOT set is_streaming to false, neither kill the 
        read_woker thread, because the thread is started only upon connection with
        the port: killing the thread (or equivalently setting is_streaming to False,
        operation that allows the read_worker's run method to terminate) will as a 
        result negate the possibility to read the port (user would have to disconnect
        and reconnect).
        """
        if checked:
            csv_exporter.close_csv_file()
            self.read_worker.send(wrk.STOP_STREAM_CMD)
            logger.info("Measurement stopped")            
            csv_exporter.PSoC_res_dict.update({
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
            })
            self.res_stream_btn.setChecked(False)
            self.res_stream_btn.setDisabled(False)
            self.manage_hydro_btn.setChecked(False)
            self.manage_hydro_btn.setDisabled(False)
            # Enable checkboxes after measurement
            self.s1_10k_checkbox.setChecked(False)
            self.s1_4_7k_checkbox.setChecked(False)
            self.s2_10k_checkbox.setChecked(False)
            self.s2_4_7k_checkbox.setChecked(False)
            self.s1_10k_checkbox.setDisabled(False)
            self.s1_4_7k_checkbox.setDisabled(False)
            self.s2_10k_checkbox.setDisabled(False)
            self.s2_4_7k_checkbox.setDisabled(False)
      
    @QtCore.pyqtSlot(bool)
    def manage_hydro_ev_pump(self, checked):
        """!
        @brief Manage the input and output hydro sytems.

        Simply opens up a dialog window in which the user can visualize the 
        actual configuration of the hydraulic system and can modify it in order to
        set it the way he needs to.
        """
        if checked:
            logger.debug("Hydraulic System Configuration modification requested.")
            self.dlg = displays.HydroSysDialog(self.read_worker, self.hydro_system_state, self)
            if self.dlg.exec_():
                self.hydro_system_state = self.dlg.get_hydro_system_state()
                logger.info("Hydraulic System Configuration modified.")
            else:
                logger.info("Hydraulic System Configuration modification canceled.")

        self.res_stream_btn.setChecked(False)
        self.res_stream_btn.setDisabled(False)
        self.stop_stream_btn.setChecked(False)
        self.manage_hydro_btn.setChecked(False)


    @QtCore.pyqtSlot(bool)
    def increase_ref_temp(self, checked):
        """!
        @brief Increase reference temperature of the chamber.
        """
        if checked:
            self.read_worker.send(wrk.INCREASE_TEMP_CMD)
            logger.info("Increase the reference temperature by 1 °C")
            self.res_stream_btn.setChecked(False)
            self.res_stream_btn.setDisabled(False)
            self.stop_stream_btn.setChecked(False)
            self.increase_temp_btn.setChecked(False)
            self.start_heating_btn.setChecked(False)

    @QtCore.pyqtSlot(bool)
    def decrease_ref_temp(self, checked):
        """!
        @brief Decrease reference temperature of the chamber.
        """
        if checked:
            self.read_worker.send(wrk.DECREASE_TEMP_CMD)
            logger.info("Decrease the reference temperature by 1 °C")
            self.res_stream_btn.setChecked(False)
            self.res_stream_btn.setDisabled(False)
            self.stop_stream_btn.setChecked(False)
            self.decrease_temp_btn.setChecked(False)
            self.start_heating_btn.setChecked(False)

    @QtCore.pyqtSlot(bool)
    def send_heating_cmd(self, checked):
        """!
        @brief Start the heating process of the chamber.
        """
        if checked:

            csv_exporter.initialize_csv_file()

            self.res_stream_btn.setChecked(False)
            self.res_stream_btn.setDisabled(True)
            self.stop_stream_btn.setChecked(False)
            self.increase_temp_btn.setChecked(False)
            self.increase_temp_btn.setDisabled(True)
            self.decrease_temp_btn.setChecked(False)
            self.decrease_temp_btn.setDisabled(True)
            self.manage_hydro_btn.setDisabled(True)

            self.read_worker.send(wrk.SEND_HEAT_CMD)
            logger.info("Start the heating process based on reference temperature")

            logger.debug("Heating Process is ongoing...")
            self.dlg = displays.HeatTempDialog(self.read_worker, self)
            self.read_worker.signals.temperature_updated.connect(self.dlg.update_temperatures)  # Connect the signal to the dialog
            self.dlg.start_timer()  # Start the timer

            if self.dlg.exec_():
                logger.info("Heating Process completed, reference temperature reached.")
            else:
                logger.info("Heating Process stopped.")
                self.start_heating_btn.setChecked(False)

            self.res_stream_btn.setDisabled(False)
            self.manage_hydro_btn.setDisabled(False)
    
    def handle_checkbox_state(self, active_checkbox, other_checkbox):
        """!
        @brief Handle mutual exclusivity of checkboxes.
        """
        if active_checkbox.isChecked():
            other_checkbox.setDisabled(True)
        else:
            other_checkbox.setDisabled(False)

    def send_serial_based_on_configuration(self):
        """!
        @brief Send a character through serial based on S1 and S2 configurations.
        """
        if self.s1_10k_checkbox.isChecked():
            self.read_worker.send('m')  # Send 'm' for S1 10k
            logger.info("Sent 'm' for S1 10k configuration")
        elif self.s1_4_7k_checkbox.isChecked():
            self.read_worker.send('n')  # Send 'n' for S1 4.7k
            logger.info("Sent 'n' for S1 4.7k configuration")

        if self.s2_10k_checkbox.isChecked():
            self.read_worker.send('o')  # Send 'o' for S2 10k
            logger.info("Sent 'o' for S2 10k configuration")
        elif self.s2_4_7k_checkbox.isChecked():
            self.read_worker.send('p')  # Send 'p' for S2 4.7k
            logger.info("Sent 'p' for S2 4.7k configuration")


    #######################
    # SCAN WORKER SIGNALS #
    #######################
    def scanworker_error(self, text):
        """!
        @brief No target device found on any port. Adjust status bar label and COM port list.
        """
        self.status_label.setText("Searching for target device...")
        self.com_list_widget.clear()

        if "setup" in text:
            # Device was found, but connection failed.. automatically re-start the search
            self.scan_worker.device_found = False

            
    def update_port_list(self, port):
        """!
        @brief Update serial port list widget based on in-use ones.
        """
        if self.com_list_widget.findText(port) == -1: # avoids duplicates
            self.com_list_widget.addItems([port])
        self.com_list_widget.setCurrentText(port)



    ######################
    # BAR WORKER SIGNALS #
    ######################
    def update_progress(self, progress):
        """!
        @brief Update progress bar.
        """
        self.progress_bar.setValue(progress)


    def check_progress(self):
        """!
        @brief Manage progress bar.
        """
        if wrk.CONNECTION_STATUS != wrk.DEVICE_CONN:
            # setup progress bar worker
            self.bar_worker = wrk.BarWorker() # needs to be re defined
            self.bar_worker.signals.progress.connect(self.update_progress)
            self.bar_worker.signals.finished.connect(self.check_progress)
            # execute the worker
            self.threadpool.start(self.bar_worker)
        else:
            # remove widgets from status bar
            time.sleep(1)
            self.status_bar.removeWidget(self.progress_bar)
            self.status_bar.removeWidget(self.status_label)
            # enable the interface and set status tips (not done before to avoid hiding the progress bar)
            self.conn_btn.setDisabled(False)
            self.conn_btn.setChecked(True)
            self.id_txt.setStatusTip("Insert identifier for .csv file. Max 10 char allowed")
            self.csv_export_icon.setStatusTip("Enable/Disable .csv export")
            self.res_stream_btn.setStatusTip("Start resistance measurement with ST readout circuit")
            self.stop_stream_btn.setStatusTip("Stop any active streaming")
            self.increase_temp_btn.setStatusTip("Increase reference temperature by 1")
            self.decrease_temp_btn.setStatusTip("Decrease reference temperature by 1")
            self.start_heating_btn.setStatusTip("Send reference temperature to target device")
            self.manage_hydro_btn.setStatusTip("Send hydraulic system configuration to microcontroller")
            self.clear_btn.setStatusTip("Clear 'Reading...' tab history")
            self.s1_10k_checkbox.setStatusTip("Select S1 10k configuration")
            self.s1_4_7k_checkbox.setStatusTip("Select S1 4.7k configuration")
            self.s2_10k_checkbox.setStatusTip("Select S2 10k configuration")
            self.s2_4_7k_checkbox.setStatusTip("Select S2 4.7k configuration")
            self.logger_txt.setStatusTip("Logging information display")
            self.com_list_widget.setStatusTip("List of eligible ports")
            self.conn_btn.setStatusTip("Connect/Disconnect from serial port")

            logger.success("GUI connected with device on port {}.".format(self.com_list_widget.currentText()))



    #######################
    # READ WORKER SIGNALS #
    #######################
    def handle_data(self, packet_type, data):
        """!
        @brief Update output_window, respective dictionaries and plots.
        
        Update the output_window widget to display what has been read on serial port.
        It also updates the appropriate plots based on type of data read.
        """
        if packet_type != "Potentiometer calibration":
            # Calibration data have their own visualization window (inside PotCalDialog)
            for i in range(0, len(data)-4):
                self.graph_tab.output_window.append(str(data[i]))
                self.graph_tab.output_window.moveCursor(QtGui.QTextCursor.End)
        if packet_type == "Reset info":
            # reset stream buttons to reflect device status (not streaming)
            self.res_stream_btn.setChecked(False)
            self.stop_stream_btn.setChecked(False)
            self.increase_temp_btn.setChecked(False)
            self.decrease_temp_btn.setChecked(False)
            self.start_heating_btn.setChecked(False)
            self.manage_hydro_btn.setChecked(False)
            self.s1_10k_checkbox.setChecked(False)
            self.s1_4_7k_checkbox.setChecked(False)
            self.s2_10k_checkbox.setChecked(False)
            self.s2_4_7k_checkbox.setChecked(False)
            self.res_stream_btn.setDisabled(False)
            self.stop_stream_btn.setDisabled(False)
            self.hydro_system_state = {
                'input_hydro': False,
                'output_hydro' : False
            }
            
            # clear plots
            self.graph_tab.clear_plot(self.graph_tab.psoc_r_graph)
            self.graph_tab.clear_plot(self.graph_tab.psoc_r2_graph)
            self.graph_tab.clear_plot(self.graph_tab.temperature_window)
            self.graph_tab.clear_plot(self.graph_tab.pressure_window)
            self.graph_tab.clear_plot(self.graph_tab.humidity_window)
        elif packet_type == "Potentiometer calibration":
            # update window
            pass
        elif packet_type == "PSoC res measurement":
            
            # Append data to the CSV file
            csv_exporter.append_to_csv_file(data)
            
            # Plot data in graphs and store data in csv file
            self.graph_tab.update_plot(data[0], self.graph_tab.x_psoc_r, self.graph_tab.y_psoc_ref, self.graph_tab.psoc_rRefS1_line)
            csv_exporter.PSoC_res_dict['Reference S1'].append(data[0])
            self.graph_tab.update_plot(data[1], self.graph_tab.x_psoc_r, self.graph_tab.y_psoc_r, self.graph_tab.psoc_rSenseS1_line)
            csv_exporter.PSoC_res_dict['Sense S1'].append(data[1])
            self.graph_tab.update_plot(data[2], self.graph_tab.x_psoc_r2, self.graph_tab.y_psoc_ref2, self.graph_tab.psoc_rRefS2_line)
            csv_exporter.PSoC_res_dict['Reference S2'].append(data[2])
            self.graph_tab.update_plot(data[3], self.graph_tab.x_psoc_r2, self.graph_tab.y_psoc_r2, self.graph_tab.psoc_rSenseS2_line)
            csv_exporter.PSoC_res_dict['Sense S2'].append(data[3])
            self.graph_tab.update_plot(data[4], self.graph_tab.x_press, self.graph_tab.y_press, self.graph_tab.pressure_line)
            csv_exporter.PSoC_res_dict['Pressure'].append(data[4])
            self.graph_tab.update_plot(data[5], self.graph_tab.x_temp, self.graph_tab.y_temp, self.graph_tab.temperature_line)
            csv_exporter.PSoC_res_dict['Temperature'].append(data[5])
            self.temp_value.setText(str(data[5]))
            self.graph_tab.update_plot(data[6], self.graph_tab.x_hum, self.graph_tab.y_hum, self.graph_tab.humidity_line)
            csv_exporter.PSoC_res_dict['Humidity'].append(data[6])
            csv_exporter.PSoC_res_dict['PID Voltage'].append(data[7])
        elif packet_type == "Temperature measurement":

            # Append data to the CSV file
            csv_exporter.append_to_csv_file([data[1],data[2]])

            self.temp_value.setText(str(data[0]) + " °C")
            self.read_worker.signals.temperature_updated.emit([data[0],data[1],data[2]]) # update the dialog window
            csv_exporter.PSoC_res_dict['Heating Temp'].append(data[1])
            csv_exporter.PSoC_res_dict['Heating PID'].append(data[2])


    def check_serialport_status(self, port_name, status):
        """!
        @brief Handle the status of the serial port connection.

        Available status:
            - 0  --> Error during opening of serial port
            - 1  --> Serial port opened correctly
            - 2  --> Error during reading of serial port
        """
        if status == 0:
            self.conn_btn.setChecked(False)
            self.read_worker.is_streaming = False
            dlg = QMessageBox(self)
            dlg.setWindowTitle("Warning")
            dlg.setText("Failed to open port {}. Please check the connection and try again.".format(port_name))
            dlg.setStandardButtons(QMessageBox.Ok)
            dlg.setIcon(QMessageBox.Warning)
            button = dlg.exec_()
        elif status == 1:
            # clear user line and serial interface tab
            self.graph_tab.output_window.clear()
            # enable all the widgets on the interface
            self.com_list_widget.setDisabled(True) # disable the possibility to change COM port when already connected
            self.res_stream_btn.setDisabled(False)
            self.stop_stream_btn.setDisabled(False)
            self.increase_temp_btn.setDisabled(False)
            self.decrease_temp_btn.setDisabled(False) 
            self.start_heating_btn.setDisabled(False)
            self.manage_hydro_btn.setDisabled(False)
            self.clear_btn.setDisabled(False)
            self.graph_tab.setDisabled(False)
            self.s1_10k_checkbox.setDisabled(False)
            self.s1_4_7k_checkbox.setDisabled(False)
            self.s2_10k_checkbox.setDisabled(False)
            self.s2_4_7k_checkbox.setDisabled(False)
            self.conn_btn.setText(
                "Disconnect from port {}".format(port_name)
            )
        elif status == 2:
            self.conn_btn.setChecked(False)
            # this error is due to port disconnection, so the device
            # has to be reconnected --> will be reset --> it won't stream once reset
            # --> we can set streaming buttons as default to not confuse the user
            self.stop_stream_btn.setChecked(False)
            self.res_stream_btn.setChecked(False)
            self.read_worker.is_streaming = False
            dlg = QMessageBox(self)
            dlg.setWindowTitle("Warning")
            dlg.setText("Cannot communicate with port {}. Please check the connection and try again.".format(port_name))
            dlg.setStandardButtons(QMessageBox.Ok)
            dlg.setIcon(QMessageBox.Warning)
            button = dlg.exec_()


    ###############
    #  UTILITIES  #
    ###############
    def port_changed(self):
        """!
        @brief Update conn_btn label based on selected port.
        """
        self.port_text = self.com_list_widget.currentText()
        self.conn_btn.setText("Connect to port {}".format(self.port_text))


    def ExitHandler(self):
        """!
        @brief Kill every possible running thread upon exiting application.

        N.B: Due to the time it takes to scan each single port, if prematurely
        interupted the scan_worker thread may raise a RuntimeError in the terminal
        BUT its functions using a serial port are designed to also close it, so
        after very few seconds (necessary to terminate the operations) the app can 
        be runned again without any problem.
        """
        displays.KILL = True # avoids printing to a not-anymore-existing widget
        self.scan_worker.is_killed = True
        self.bar_worker.is_killed = True
        self.read_worker.is_streaming = False
        self.read_worker.is_killed = True


    def update_log_window(self, text):
        """!
        @brief Update the logger display.
        """
        self.logger_txt.append(text)
        self.logger_txt.moveCursor(QtGui.QTextCursor.End)

    @QtCore.pyqtSlot(str)
    def change_csv_id(self, id):
        """!
        @brief Update the csv identifier with user input.
        """
        csv_exporter.id = id.replace(' ','-') # avoid spaces in the id


    def doExportcsv(self, checked):
        """!
        @brief Enable csv export.
        """
        if checked:
            logger.info("Data export to .csv file enabled")
            csv_exporter.EXPORT = True
        else:
            logger.info("Data export to .csv file disabled")
            csv_exporter.EXPORT = False



#############
#  RUN APP  #
#############
if __name__ == '__main__':
    app = QApplication(sys.argv)
    w = MainWindow()
    app.aboutToQuit.connect(w.ExitHandler)
    w.show()
    sys.exit(app.exec_())