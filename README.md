# Code for temperature-controlled MIP-based eNose
This repository contains the fw and the GUI required to operate the temperature-controlled electronic nose built around custom MIP sensors.
- FW is intended for the TM32L432KC Nucleo-32 board

# Electronic Nose User Manual

## 1. Powering On
- Power the device and ensure that the Bluetooth module is in **pairing mode** (the red and blue LEDs should flash alternately).

## 2. Connecting the Device
- Open the **GUI** on your PC and wait for the device to connect automatically.  
- If the connection fails, press the **reset button** on the microcontroller.

## 3. File Setup
- Once connected, enter the desired **file name** and click on the **save icon** to store the data.

## 4. Sensor and Temperature Selection
- Select **MIP** or **PVP** depending on the type of sensors being analyzed.  
- Choose the **desired internal temperature** for the following experimental phases.

## 5. Device Sealing
- Before starting any procedure, **screw in the front port** to properly seal the device.

## 6. Procedure Selection
- Choose the desired operating mode:
  - **Heating**
  - **Wash-out**
  - **Sensing**

## 7. Wash-Out and Desorption Phases
- During the **wash-out phase** and **desorption cycles** of the sensing phase, connect the **inlet pump (black tube)** to the **nitrogen source**.

## 8. Absorption Phase
- During the **absorption phase**, connect the **inlet pump (black tube)** to the **gas bag**, previously filled with the target compound at the desired concentration.

## 9. Shutting Down
- After completing the experiment:
  1. Stop all running activities using the **GUI**.
  2. Close the application.
  3. Ensure that the Bluetooth module returns to **pairing mode**.
  4. Disconnect the device from the power supply.

---

## Recommendations

- If the data plot in the GUI freezes:
  1. Stop the sensing phase.
  2. Close the application.
  3. Repeat steps **2–6**.

- When connecting the nitrogen source, ensure that the **flow rate is not too high**, as this can block the inlet pump (you will hear a hissing sound).  
  → Reduce the flow rate until the pump resumes normal operation.

- Start the **outlet pump manually** by gently rotating it **clockwise** to help it start spinning.

- **Do not touch** the exposed circuit parts used for power management or the **Peltier cell heat sinks**, as some components may reach **high temperatures** during operation.
