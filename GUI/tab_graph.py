from PyQt5.QtWidgets import (
    QWidget, 
    QTabWidget, 
    QVBoxLayout,  
    QTextEdit
)

import pyqtgraph as pg
from pyqtgraph import PlotWidget, plot
from pyqtgraph.functions import SI_PREFIXES_ASCII

import serial_workers as wrk

##############
# TAB WIDGET #
##############
class MyTabWidget(QWidget):
    def __init__(self):
        """!
        @brief Init MyTabWidget.
        """
        super(QWidget, self).__init__()
        self.layout = QVBoxLayout()
  
        # Initialize tab screen
        self.tabs = QTabWidget()
        self.tab1 = QWidget()
        self.tab4 = QWidget()
        self.tab5 = QWidget()
        self.tab6 = QWidget()
        self.tab7 = QWidget()
        self.tab8 = QWidget()
        self.tabs.resize(300, 200)
  
        # Add tabs
        self.tabs.addTab(self.tab1, "Reading...")
        self.tabs.addTab(self.tab4, "Sensor S1")
        self.tabs.addTab(self.tab5, "Sensor S2")
        self.tabs.addTab(self.tab6, "Temperature")
        self.tabs.addTab(self.tab7, "Pressure")
        self.tabs.addTab(self.tab8, "Humidity")

        # Create first tab
        self.tab1.layout = QVBoxLayout(self)
        self.output_window = QTextEdit(readOnly=True)
        self.tab1.layout.addWidget(self.output_window)
        self.tab1.setLayout(self.tab1.layout)
        
        # Create fourth tab
        self.tab4.layout = QVBoxLayout(self)
        self.psoc_r_graph = PlotWidget()
        self.tab4.layout.addWidget(self.psoc_r_graph)
        self.tab4.setLayout(self.tab4.layout)

        # Create fifth tab
        self.tab5.layout = QVBoxLayout(self)
        self.psoc_r2_graph = PlotWidget()
        self.tab5.layout.addWidget(self.psoc_r2_graph)
        self.tab5.setLayout(self.tab5.layout)

        # Create sixth tab
        self.tab6.layout = QVBoxLayout(self)
        self.temperature_window = PlotWidget()
        self.tab6.layout.addWidget(self.temperature_window)
        self.tab6.setLayout(self.tab6.layout)

        # Create seventh tab
        self.tab7.layout = QVBoxLayout(self)
        self.pressure_window = PlotWidget()
        self.tab7.layout.addWidget(self.pressure_window)
        self.tab7.setLayout(self.tab7.layout)

        # Create eighth tab
        self.tab8.layout = QVBoxLayout(self)
        self.humidity_window = PlotWidget()
        self.tab8.layout.addWidget(self.humidity_window)
        self.tab8.setLayout(self.tab8.layout)

        # Plot settings
            # Axes
        self.n_seconds = 30 # Number of seconds to display
        self.x_psoc_r, self.y_psoc_r, self.y_psoc_ref = self.define_axes(wrk.PSOC_RES_SAMPLE_RATE, 1)
        self.x_psoc_r2, self.y_psoc_r2, self.y_psoc_ref2 = self.define_axes(wrk.PSOC_RES_SAMPLE_RATE, 1)
        self.x_temp, self.y_temp = self.define_axes(wrk.BME280_SAMPLE_RATE, 0)
        self.x_press, self.y_press = self.define_axes(wrk.BME280_SAMPLE_RATE, 0)
        self.x_hum, self.y_hum = self.define_axes(wrk.BME280_SAMPLE_RATE, 0)
            # Add grid
        self.psoc_r_graph.showGrid(x=True, y=True)
        self.psoc_r2_graph.showGrid(x=True, y=True)
        self.temperature_window.showGrid(x=True, y=True)
        self.pressure_window.showGrid(x=True, y=True)
        self.humidity_window.showGrid(x=True, y=True)
            # Set background color
        self.psoc_r_graph.setBackground('w')
        self.psoc_r2_graph.setBackground('w')
        self.temperature_window.setBackground('w')
        self.pressure_window.setBackground('w')
        self.humidity_window.setBackground('w')
            # Add title
        self.psoc_r_graph.setTitle("Resistance S1 measurements")
        self.psoc_r2_graph.setTitle("Resistance S2 measurements")
        self.temperature_window.setTitle("BME280 Temperature Data")
        self.pressure_window.setTitle("BME280 Pressure Data")
        self.humidity_window.setTitle("BME280 Humidity Data")
            # Add axis labels
        styles = {'color':'k', 'font-size':'15px'}
        self.psoc_r_graph.setLabel('left', 'Resistance [Ohm]', **styles)
        self.psoc_r_graph.setLabel('bottom', 'Time [s]', **styles)
        self.psoc_r2_graph.setLabel('left', 'Resistance [Ohm]', **styles)
        self.psoc_r2_graph.setLabel('bottom', 'Time [s]', **styles)
        self.temperature_window.setLabel('left', 'Temperature [°C]', **styles)
        self.temperature_window.setLabel('bottom', 'Time [s]', **styles)
        self.pressure_window.setLabel('left', 'Pressure [hPa]', **styles)
        self.pressure_window.setLabel('bottom', 'Time [s]', **styles)
        self.humidity_window.setLabel('left', 'Humidity [%]', **styles)
        self.humidity_window.setLabel('bottom', 'Time [s]', **styles)
            # Add legend
        self.psoc_r_graph.addLegend()
        self.psoc_r2_graph.addLegend()
        self.temperature_window.addLegend()
        self.pressure_window.addLegend()
        self.humidity_window.addLegend()

        # Plot data
        self.psoc_rRefS1_line = self.plot(self.psoc_r_graph, self.x_psoc_r, self.y_psoc_ref, 'Reference Res S1', 'b')
        self.psoc_rSenseS1_line = self.plot(self.psoc_r_graph, self.x_psoc_r, self.y_psoc_r, 'Sense Res S1', 'r')
        self.psoc_rRefS2_line = self.plot(self.psoc_r2_graph, self.x_psoc_r2, self.y_psoc_ref2, 'Reference Res S2', 'b')
        self.psoc_rSenseS2_line = self.plot(self.psoc_r2_graph, self.x_psoc_r2, self.y_psoc_r2, 'Sense Res S2', 'r')
        self.temperature_line = self.plot(self.temperature_window, self.x_temp, self.y_temp, 'Temperature', 'k')
        self.pressure_line = self.plot(self.pressure_window, self.x_press, self.y_press, 'Pressure', 'k')
        self.humidity_line = self.plot(self.humidity_window, self.x_hum, self.y_hum, 'Humidity', 'k')

        # Add tabs to widget
        self.layout.addWidget(self.tabs)
        self.setLayout(self.layout)
        

    def plot(self, graph, x, y, curve_name, color):
        """!
        @brief Draw graph.
        """
        pen = pg.mkPen(color=color)
        line = graph.plot(x, y, name=curve_name, pen=pen)
        return line

  
    def update_plot(self, data, x_array, y_array, plot_line):
        """!
        @brief Update graph line with new data received.
        """
        # Update y values
        y_array.append(y_array.pop(0))
        y_array[-1] = data

        # Update plot with new values
        plot_line.setData(x_array, y_array)


    def clear_plot(self, graph):
        """!
        @brief Clear graph to account for sample rate changes.

        To always visualize seconds along the x axis while accounting for possible
        changes in the sample rate induced by the user, there is the need to re-
        compute the x axis whenever this happens, and update the corresponding plot.
        """
        
        if graph == self.psoc_r_graph:
            # Re-define axes
            self.x_psoc_r, self.y_psoc_r, self.y_psoc_ref = self.define_axes(wrk.PSOC_RES_SAMPLE_RATE, 1)

            # Adjust lines
            self.psoc_rRefS1_line.setData(self.x_psoc_r, self.y_psoc_ref)
            self.psoc_rSenseS1_line.setData(self.x_psoc_r, self.y_psoc_r)
        elif graph == self.psoc_r2_graph:
            # Re-define axes
            self.x_psoc_r2, self.y_psoc_r2, self.y_psoc_ref2 = self.define_axes(wrk.PSOC_RES_SAMPLE_RATE, 1)

            # Adjust lines
            self.psoc_rRefS2_line.setData(self.x_psoc_r2, self.y_psoc_ref2)
            self.psoc_rSenseS2_line.setData(self.x_psoc_r2, self.y_psoc_r2)


    def define_axes(self, sample_rate, flag_res):
        """!
        @brief Define the x axis (and init y to 0) according to sample rate.

        The dependency on the sample rate is needed to adjust from sample per
        seconds to seconds (which is the units displayed on the x axis)
        """
        n_points = self.n_seconds * sample_rate # Number of points to plot

        time_between_points = (self.n_seconds)/float(n_points)
        x_axis = [x for x in range(-n_points, 0)]
        for j in range(n_points):
            x_axis[j] = -self.n_seconds + j * time_between_points
        y_axis = [0 for y in range(-n_points, 0)]

        if flag_res:
            y_axis_2 = [0 for y in range(-n_points, 0)]
            return x_axis, y_axis,y_axis_2
        else:
            return x_axis, y_axis     