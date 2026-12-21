//***********************
// Měření napětí baterií
//***********************
void read_batt()
{
  static uint8_t low_batt_counter = 0; // Počítadlo po sobě jdoucích nízkých měření
  static uint16_t filtered_A1 = 0;   // Vyhlazená hodnota ADC pro baterii A1 (EMA filtr)
  #if defined(BATTERY_A2)
    static uint16_t filtered_A2 = 0; // Vyhlazená hodnota ADC pro baterii A2 (EMA filtr)
  #endif
  
  // Pojistka po startu: Prvních 2000 ms neaktivujeme alarm (nabití filtračního kondenzátoru děliče)
  if (millis() < 2000) return;
  
  // Měření každých 100 ms pro plynulý EMA filtr (10 vzorků za sekundu)
  if (millis() - batt_timer >= 100)
  {
    batt_timer = millis(); // Reset časovače
    
    bool is_low_now = false; // Příznak poklesu napětí baterií
    
    // Měření baterie A1 (EMA filtr)
    uint16_t raw_A1 = analogRead(PIN_BATTERY_A1);
    if (filtered_A1 == 0) filtered_A1 = raw_A1; // První vzorek po zapnutí načteme hned bez zpoždění
    //else filtered_A1 = ((filtered_A1 * 3) + raw_A1 + 2) >> 2;   // Rychlý EMA filtr (váha 3/4 stará + 1/4 nová)
    //else filtered_A1 = ((filtered_A1 * 7) + raw_A1 + 4) >> 3;   // Vyvážený EMA filtr (váha 7/8 stará + 1/8 nová)
    //else filtered_A1 = ((filtered_A1 * 15) + raw_A1 + 8) >> 4;  // Silný EMA filtr (váha 15/16 stará + 1/16 nová)
    else filtered_A1 = ((filtered_A1 * 31) + raw_A1 + 16) >> 5; // Extra silný EMA filtr (váha 31/32 stará + 1/32 nová)
    
    // Převede 10-bit ADC rozsah (0 až 1023) na 8-bit rozsah telemetrie (0 až 255)
    tx_telemetry_data.batt_A1 = filtered_A1 >> 2;
    
    // Pokud napětí A1 klesne pod nastavenou mez, označíme baterii jako vybitou
    if (tx_telemetry_data.batt_A1 <= (256.0 / BATTERY_VOLTAGE_A1) * MONITORED_VOLTAGE_A1)
    {
      is_low_now = true; // Nastaví příznak poklesu napětí (spustí odpočet pro uzamčení alarmu)
    }
    
    // Měření baterie A2 (EMA filtr)
    #if defined(BATTERY_A2)
      uint16_t raw_A2 = analogRead(PIN_BATTERY_A2);
      if (filtered_A2 == 0) filtered_A2 = raw_A2; // První vzorek po zapnutí načteme hned bez zpoždění
      //else filtered_A2 = ((filtered_A2 * 3) + raw_A2 + 2) >> 2;   // Rychlý EMA filtr (váha 3/4 stará + 1/4 nová)
      //else filtered_A2 = ((filtered_A2 * 7) + raw_A2 + 4) >> 3;   // Vyvážený EMA filtr (váha 7/8 stará + 1/8 nová)
      //else filtered_A2 = ((filtered_A2 * 15) + raw_A2 + 8) >> 4;  // Silný EMA filtr (váha 15/16 stará + 1/16 nová)
      else filtered_A2 = ((filtered_A2 * 31) + raw_A2 + 16) >> 5; // Extra silný EMA filtr (váha 31/32 stará + 1/32 nová)
      
      // Převede 10-bit ADC rozsah (0 až 1023) na 8-bit rozsah telemetrie (0 až 255)
      tx_telemetry_data.batt_A2 = filtered_A2 >> 2;
      
      // Pokud napětí A2 klesne pod nastavenou mez, označíme baterii jako vybitou
      if (tx_telemetry_data.batt_A2 <= (256.0 / BATTERY_VOLTAGE_A2) * MONITORED_VOLTAGE_A2)
      {
        is_low_now = true; // Nastaví příznak poklesu napětí (spustí odpočet pro uzamčení alarmu)
      }
    #endif
    
    // Uzamkne alarm až při 20 po sobě jdoucích nízkých měřeních (20 × 100 ms = 2 sekundy pod mezí)
    // 10: Rychlejší alarm (1 sekunda pod mezí)
    // 20: Vyvážený kompromis, který spolehlivě odfiltruje krátké proudové špičky při akceleraci.
    // 30 až 50: Silnější filtrace pro modely s velkým odběrem
    if (is_low_now)
    {
      if (low_batt_counter < 20) low_batt_counter++;
      else low_batt_flag = true;
    }
    else low_batt_counter = 0;
  }
}
