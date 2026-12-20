#ifndef __radio_h__
#define __radio_h__

#include <Arduino.h>
#include <stdint.h>
#include <RF24.h> // Ovladač bezdrátového čipu nRF24L01+ (v1.4.11 nebo novější)
#include "pins.h"

// Inicializace rádiového čipu nRF24L01+
RF24 radio(PIN_CE, PIN_CSN);

// Unikátní RF adresa max. 5 bajtů (číslo nebo znak). Musí být stejná i ve vysílači
const uint8_t rf_address[] = "jirka";

// 4 silné RF kanály (mimo hlavní WiFi frekvence)
const uint8_t rf_channels[] = {12, 40, 76, 88};
uint8_t fhss_index = 0; // Ukazatel na aktuálně používaný RF kanál z tabulky

// Struktura přijímaných dat
struct rx_packet
{
  uint8_t fail_safe_flag = 0;
  uint16_t rc_data[num_rc_channels];
}
rx_data;

// Struktura odesílaných telemetrických dat (ACK Payload)
struct tx_packet
{
  uint8_t rssi = 0;
  uint8_t batt_A1 = 255;
  uint8_t batt_A2 = 255;
}
tx_telemetry_data;

// Ztráta synchronizace (uplynulo více než 6 ms bez dat) spustí nouzové hledání
const uint32_t SYNC_LOSS = 6000;
uint32_t sync_loss_timeout = 0; // Hlídač ztráty synchronizace

// Rychlé nouzové asynchronní skenování RF kanálů každé 4.5 ms, aby se synchronizoval s krokem vysílače
const uint32_t EMERGENCY_HOP = 4500;
uint32_t emergency_timer = 0; // Časovač nouzového skenování RF kanálů

// Hlídač totální ztráty signálu (Fail-Safe)
uint32_t signal_loss_timeout = 0;

// Měření kvality signálu RSSI
uint32_t rssi_timer = 0;    // Časovač měření RSSI
uint8_t packet_counter = 0; // Počítadlo úspěšně přijatých paketů
uint16_t filtered_rssi = 0; // Vyhlazená hodnota RSSI (EMA filtr)

//**************************************
// Pomocná funkce pro blikání LED diody
//**************************************
inline void blink(const uint8_t pin, uint32_t interval)
{
  digitalWrite(pin, (millis() / interval) % 2); // Zbytek po dělení časem (millis) určuje stav zapnuto/vypnuto
}

#endif // Konec __radio_h__
