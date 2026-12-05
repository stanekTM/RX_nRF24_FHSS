/*
*************************************************************************************************************
RC receiver with frequency hopping (FHSS) and telemetry (Auto-ACK Payload)
*************************************************************************************************************
Code from my repository https://github.com/stanekTM/RX_nRF24_FHSS

Optimized for RC transmitters:
DIY-Multiprotocol-TX-Module from my fork https://github.com/stanekTM/My_protocol_for_Multiprotocol-TX-Module
OpenAVRc               https://github.com/Ingwie/OpenAVRc_Dev
TX_nRF24_FHSS_Xch_LED  https://github.com/stanekTM/TX_nRF24_FHSS_Xch_LED
TX_nRF24_FHSS_2ch_OLED https://github.com/stanekTM/TX_nRF24_FHSS_2ch_OLED

Note: We use software SPI. Instructions in the "pins.h" file
*************************************************************************************************************
*/

#include <RF24.h>      // Ovladač bezdrátového čipu nRF24L01+ (v1.4.11 nebo novější)
#include <DigitalIO.h> // Knihovna pro rychlé softwarové SPI a manipulaci s piny
#include <Servo.h>     // Standardní knihovna Arduino
#include <EEPROM.h>    // Standardní knihovna Arduino
#include <avr/wdt.h>   // Knihovna pro ovládání Watchdog časovače
#include "config.h"
#include "radio.h"
#include "pins.h"
#include "pwm.h"

// Prototypy všech funkcí z vedlejších souborů, aby je kompilátor viděl v setup() i loop()
void radio_init();
void manage_rf_link();
void calculate_rssi_link();
void servo_init();
void servo_control();
void motor_init();
void motor_control();
void read_batt();
void read_fail_safe_eeprom();
void save_fail_safe_eeprom();
void set_fail_safe();
void blink(const uint8_t pin, uint32_t interval);

//***************************************
// Hlavní konfigurace systému při startu
//***************************************
void setup()
{
  // 1. Okamžité vypnutí Watchdogu po startu (prevence nekonečné smyčky po resetu)
  wdt_disable();
  
  //Serial.begin(9600);
  
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BATTERY_A1, INPUT);
  #if defined(BATTERY_A2)
    pinMode(PIN_BATTERY_A2, INPUT);
  #endif
  
  // Načíst nouzové polohy serv z EEPROM
  read_fail_safe_eeprom();
  
  // Inicializace motorů
  motor_init();
  
  // Inicializace serv
  servo_init();
  
  // Inicializace ovladače rádia
  radio_init();
  
  // Inicializace časovačů
  sync_loss_timeout = micros();
  emergency_timer = micros();
  signal_loss_timeout = millis();
  rssi_timer = millis();
  batt_timer = millis();
  
  // 2. Aktivace bezpečnostní pojistky Watchdog na interval 500 ms
  wdt_enable(WDTO_500MS);
}

//**********************************
// Hlavní opakovací smyčka programu
//**********************************
void loop()
{
  // Na začátku každé smyčky musíme "nakrmit psa", jinak se Arduino za 500 ms zresetuje
  wdt_reset();
  
  // Příjem a vysílaní telemetrických dat
  manage_rf_link();
  
  // Měření kvality signálu RSSI
  calculate_rssi_link();
  
  // Uložit nouzové polohy serv do EEPROM
  save_fail_safe_eeprom();
  
  // Měření napětí baterií
  read_batt();
}

//*****************************************************
// Funkce pro blikání LED diody bez zpoždění procesoru
//*****************************************************
void blink(const uint8_t pin, uint32_t interval)
{
  digitalWrite(pin, (millis() / interval) % 2); // Zbytek po dělení časem (millis) určuje stav zapnuto/vypnuto
}
