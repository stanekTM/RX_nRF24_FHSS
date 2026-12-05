//*******************
// Inicializace serv
//*******************
void servo_init()
{
  #if defined(SERVO)
    // Připojení všech definovaných serv k jejich výstupním pinům a okamžité nastavení bezpečné polohy
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
    {
      servo[i].attach(servo_pins[i]);
      servo[i].writeMicroseconds(eeprom_fail_safe_data[i]);
    }
  #endif
}

//*******************
// Řízení serv
//*******************
void servo_control()
{
  #if defined(SERVO)
    // Aktualizace polohy všech serv podle přijatých dat z vysílače
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
    {
      // Index [NUM_MOTORS + i] automaticky posouvá čtení kanálů až za kanály obsazené motory
      servo[i].writeMicroseconds(rx_data.rc_data[NUM_MOTORS + i]);
      
      //Serial.printf("%d-%d\n", i, rx_data.rc_data[NUM_MOTORS + i]);
    }
  #endif
}
