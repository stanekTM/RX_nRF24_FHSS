# RC receiver for motors and servos
RC receiver with frequency hopping (FHSS) and telemetry (Auto-ACK Payload), built on the Arduino platform.

## Features and functions
* **FHSS** Rapid hopping between 4 strong RF channels (12, 40, 76, 88) outside the main WiFi frequencies.
* **Transmission rate** 1 Mbps (for support of the newer nRF52 generation).
* **Constant latency / period** 4.5 ms (222 Hz).
* **Fail-Safe**
  * Writing servo emergency positions to EEPROM memory (triggered from the transmitter).
  * In the event of a signal loss exceeding 400 ms, the receiver sets all servos to failsafe positions and the motors to a fixed neutral setting (1500 us, idling / brake).
* **RC channels** from 2 to 14 with 16-bit pulse resolution (1000–2000 us).
  * Up to 14 PWM servo outputs (ATmega328PB only).
  * Separate outputs for servos and motors, or the option to combine both.
* **Telemetry**
  * 2 analog inputs with 8-bit resolution (0–255).
  * RSSI counting successfully delivered packets with 8-bit resolution limited to (0–100).
* **Status LED mode**
  * Permanently lights: Normal operation, the signal is fine, and the batteries are charged.
  * Rapid flashing (100 ms): Fail-Safe activated (signal loss lasts longer than 400 ms).
  * Medium flashing (300 ms): Low battery voltage A1 or A2.
  * Slow flashing (500 ms): Writing emergency servo positions to EEPROM memory is in progress.

## Supported hardware
* Transceiver Nordic Semiconductor nRF24L01+.
* AVR ATmega328P microcontroller or the more advanced ATmega328PB.
* You can use any motor driver that utilizes 2 PWM control inputs for forward and reverse operation e.g. Mixic for two motors (MX1208, MX1508, MX1515, MX1616, MX1919,...) or one engine (MX116, MX608, MX512, MX612,...).
  * Note: The code is not suitable for motor drivers that use 1 PWM signal and 2 logic inputs for forward and reverse direction per motor e.g. Toshiba Semiconductor TB6612FNG (it unnecessarily uses 2 extra pins to control two motors!).
* Supplementary hardware: For some PCBs added transponder for wheel measurement CMOSTEK CMT2150A.

## Compatible with RC transmitters
* [**OpenAVRc**](https://github.com/Ingwie/OpenAVRc_Dev)
* [**DIY-Multiprotocol-TX-Module (OpenTX / EdgeTX)**](https://github.com/stanekTM/My_protocol_for_Multiprotocol-TX-Module) from my fork
* [**TX_nRF24_FHSS_2ch_OLED**](https://github.com/stanekTM/TX_nRF24_FHSS_2ch_OLED)
* [**TX_nRF24_FHSS_Xch_LED**](https://github.com/stanekTM/TX_nRF24_FHSS_Xch_LED)

## Receiver configuration description
We use software SPI. The instructions are [**here**](https://nrf24.github.io/RF24/md_docs_2arduino.html#autotoc_md227)
```cpp
#define SOFTSPI
#define SOFT_SPI_SCK_PIN   A2
#define SOFT_SPI_MOSI_PIN  A3
#define SOFT_SPI_MISO_PIN  A4
```

Examples in the [**config.h**](RX_nRF24_FHSS/config.h) file
```cpp
#define PIN_LED         2  // Custom pin for LED diode (default is A5)
#define PIN_BATTERY_A1  A7 // Custom analog pin for battery A1 (default is A6, only A5 or A7 available)
#define PIN_BATTERY_A2  A6 // Custom analog pin for battery A2 (default is A7, only A5 or A6 available)

#define BATTERY_VOLTAGE_A1    4.2  // Maximum rated voltage of the A1 receiver battery (e.g., 1S LiPo)
#define MONITORED_VOLTAGE_A1  3.45 // Minimum voltage of receiver battery A1 for triggering the alarm

// If the profile also uses a second battery, add:
#define BATTERY_A2                 // Enables measurement of the second battery A2
#define BATTERY_VOLTAGE_A2    8.4  // Maximum rated voltage of the A2 receiver battery (e.g., 2S LiPo)
#define MONITORED_VOLTAGE_A2  6.9  // Minimum voltage of receiver battery A2 for triggering the alarm

#define SERVO                             // Enables servo outputs (up to 14 servos, ATmega328PB only)
const uint8_t servo_pins[] = {2, 3, ...}; // Selection of output pins for connected servos

#define NUM_MOTORS // Number of connected motors (1 to 2)

#define MIX_TANK // Enables Tank / Arcade mix for two motors

#define TIMER.._30HZ to 31250HZ // Sets timer PWM frequency according to motor type

// Setting motor limits in % (0 to 100)
#define REACTION_MOTOR_T2 15  // Motor starting response. Prevents initial magnetic resistance of the rotor
#define MAX_FWD_MOTOR_T2  100 // Maximum permitted power for the forward direction
#define MAX_REV_MOTOR_T2  50  // Maximum permitted power for the reverse direction (e.g., safer reversing)
#define BRAKE_MOTOR_T2    0   // Braking force during stopping (0 = idling, 100 = maximum brake)
```

## Photo gallery and video samples
### Buggy 1:32 (2 motors)

<table border="0">
<tr>
<td><a href="https://youtu.be/E0pgMNPuYU4"><img src="documents/micro_rx_youtube.png"></a></td>
</tr>
</table>

<table border="0">
<tr>
<td><img src="documents/1micro_rx_schema.png"></td>
<td><img src="documents/2micro_rx_layout.png"></td>
</tr>
</table>

<table border="0">
<tr>
<td><img src="documents/3micro_rx_top.jpg"></td>
<td><img src="documents/4micro_rx_bottom.jpg"></td>
</tr>
</table>

### Eachine Monster (2 motors with mix)

<table border="0">
<tr>
<td><a href="https://youtu.be/AYgY5UkVnUM"><img src="documents/rx_mix_tank_arcade_youtube.png"></a></td>
</tr>
</table>

### Ferari F-40 (1 motor + 1 servo)

<table border="0">
<tr>
<td><a href="https://youtu.be/jPN5YdQ-3K0"><img src="documents/rx_servo_motor_youtube.png"></a></td>
</tr>
</table>
