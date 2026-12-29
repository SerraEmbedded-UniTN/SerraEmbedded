/*
- ======================================================================================
- ESP32-S3 N16R8 CAM HARDWARE PINOUT & ASSIGNMENT MAP
- ======================================================================================
 *
- Instructions for Team Members:
- 1. Check the ASCII diagram below for [FREE] pins before wiring new components.
- 2. Update the ASCII diagram with your Component (keep '|' aligned!).
- 3. Add the corresponding #define macro in the "ASSIGNED PINS" section below.
- 4. Commit and push your changes to GitHub before flashing the board.
 *
- Legend:
- - [FREE]     : Available for use
- - [RESERVED] : Used internally by the ESP32-S3 (Camera, PSRAM, UART, Onboard LED)
- - [CAUTION]  : Strapping pins or input-only pins (check datasheet before using)
 *
-                                       [ ESP32-S3 ANTENNA ]
-                                     +----------------------+
-                                     |  [####]              |
-                                     |  [####]              |
-                                     |                      |
-             Power 3.3V (Sensors) -- |  [3V3]         [TX]  | -- [RESERVED] Serial Debug (GPIO43)
-                     Reset Button -- |  [RST]         [RX]  | -- [RESERVED] Serial Debug (GPIO44)
-            [RESERVED] CAM_SIOD   -- |  [ 4]          [ 1]  | -- Soil Moisture #1 (ADC1_CH0)
-            [RESERVED] CAM_SIOC   -- |  [ 5]          [ 2]  | -- Soil Moisture #2 (ADC1_CH1)
-            [RESERVED] CAM_VYSNC  -- |  [ 6]          [42]  | -- [FREE / RESERVED I2C SCL - ADS1115]
-            [RESERVED] CAM_HREF   -- |  [ 7]          [41]  | -- [FREE / RESERVED I2C SDA - ADS1115]
-            [RESERVED] CAM_XCLK   -- |  [15]          [40]  | -- Water Pump #3 (MOSFET #1 - CH3)
-            [RESERVED] CAM_Y9     -- |  [16]          [39]  | -- Water Pump #2 (MOSFET #1 - CH2)
-            [RESERVED] CAM_Y8     -- |  [17]          [38]  | -- Water Pump #1 (MOSFET #1 - CH1)
-            [RESERVED] CAM_Y7     -- |  [18]          [37]  | -- [RESERVED] Internal PSRAM
-            [RESERVED] CAM_Y4     -- |  [ 8]          [36]  | -- [RESERVED] Internal PSRAM
-             Soil Moisture #3     -- |  [ 3]          [35]  | -- [RESERVED] Internal PSRAM
-            [CAUTION] Input-Only  -- |  [46]          [ 0]  | -- [RESERVED] Boot Button
-            [RESERVED] CAM_Y3     -- |  [ 9]          [45]  | -- Grow Light PWM (MOSFET #2 - CH2)
-            [RESERVED] CAM_Y5     -- |  [10]          [48]  | -- [RESERVED] Onboard RGB LED (WS2812)
-            [RESERVED] CAM_Y2     -- |  [11]          [47]  | -- HC-SR04 Echo (via 1k/2k Voltage Divider)
-            [RESERVED] CAM_Y6     -- |  [12]          [21]  | -- HC-SR04 Trigger
-            [RESERVED] CAM_PCLK   -- |  [13]          [20]  | -- Cooling Fan 12V (MOSFET #2 - CH1)
-             DHT22 Temp/Humidity  -- |  [14]          [19]  | -- [FREE] (MOSFET #1 - CH4 Spare)
-             Power 5V (Step-Down) -- |  [5V]          [GND] | -- Common Ground (12V / 5V / ESP32)
-                                     |                      |
-                                     |   [USB-C]   [USB]    |
-                                     +----------------------+
 */

#pragma once

// ======================================================================================
// ASSIGNED PINS (Active Hardware Configuration - Wi-Fi + Camera Safe)
// ======================================================================================

// --- Environmental & Level Sensors ---
#define PIN_DHT22           14  // Digital 1-Wire (requires 4.7k-10k pull-up to 3.3V)
#define PIN_HCSR04_TRIG     21  // Ultrasonic Trigger (3.3V direct)
#define PIN_HCSR04_ECHO     47  // Ultrasonic Echo (MUST use 1k/2k resistor divider 5V->3.3V)

// --- Water Tank Geometry (temporary, to be measured) ---
#define WATER_TANK_SENSOR_TO_BOTTOM_CM  28.0f  // Sensor face -> inside bottom of tank
#define WATER_TANK_MAX_LEVEL_CM         20.0f  // Water height when full (<= sensor_to_bottom)
#define WATER_TANK_FULL_VOLUME_CL       300.0f // Volume in centilitres when full (50 L)

// --- 4-Channel MOSFET Board #1 (12V Inductive Loads - Use 1N4007 Flyback Diodes) ---
#define PIN_PUMP_1          38  // MOSFET #1 CH1 - Water Pump #1 (12V)
#define PIN_PUMP_2          39  // MOSFET #1 CH2 - Water Pump #2 (12V)
#define PIN_PUMP_3          40  // MOSFET #1 CH3 - Water Pump #3 (12V)
// Note: MOSFET #1 CH4 is currently spare (can be wired to GPIO 19 if needed)

// --- 4-Channel MOSFET Board #2 (Fan & Lighting) ---
#define PIN_FAN             20  // MOSFET #2 CH1 - Cooling Fan 12V (ON/OFF or PWM)
#define PIN_GROW_LIGHT_PWM  45  // MOSFET #2 CH2 - 5V Grow Light Strip (LEDC PWM 1kHz-5kHz)
// Note: MOSFET #2 CH3 & CH4 are currently spare

// ======================================================================================
// EXPANDABLE SOIL MOISTURE SENSORS (3 Native ADC1 -> Up to 10+ via I2C ADS1115)
// ======================================================================================

// Uncomment the line below when adding ADS1115 I2C ADC modules on GPIO 41 & 42:
// #define USE_I2C_SOIL_EXPANSION

#define SOIL_SENSORS_COUNT  3   // Change to 6, 7, or 10 when expanding

// Native ADC1 pins (Compatible with active Wi-Fi)
#define PIN_SOIL_1          1   // ADC1_CH0
#define PIN_SOIL_2          2   // ADC1_CH1
#define PIN_SOIL_3          3   // ADC1_CH2 (Strapping pin - safe for analog sensor)

static const int NATIVE_SOIL_PINS[3] = { PIN_SOIL_1, PIN_SOIL_2, PIN_SOIL_3 };

// Reserved I2C Bus for Future Expansion (ADS1115 #1 addr 0x48, ADS1115 #2 addr 0x49)
#define PIN_EXPANSION_SDA   41
#define PIN_EXPANSION_SCL   42

// ======================================================================================
// SYSTEM / RESERVED PINS (Internal Camera, PSRAM & Debug - Do Not Reassign)
// ======================================================================================

// Onboard Camera (OV3660)
#define PIN_CAM_SIOD        4
#define PIN_CAM_SIOC        5
#define PIN_CAM_VSYNC       6
#define PIN_CAM_HREF        7
#define PIN_CAM_XCLK        15
#define PIN_CAM_Y9          16
#define PIN_CAM_Y8          17
#define PIN_CAM_Y7          18
#define PIN_CAM_Y4          8
#define PIN_CAM_Y3          9
#define PIN_CAM_Y5          10
#define PIN_CAM_Y2          11
#define PIN_CAM_Y6          12
#define PIN_CAM_PCLK        13

// System & Memory
#define PIN_BOOT_BUTTON     0
#define PIN_PSRAM_1         35
#define PIN_PSRAM_2         36
#define PIN_PSRAM_3         37
#define PIN_UART0_TX        43
#define PIN_UART0_RX        44
#define PIN_STRAPPING_LOG   46  // Input-only / Boot log strapping pin
#define PIN_ONBOARD_RGB     48  // WS2812 Addressable LED