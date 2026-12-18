//*************************************
// Načíst nouzové polohy serv z EEPROM
//*************************************
void read_fail_safe_eeprom()
{
  EEPROM.get(EEPROM_ADDRESS, eeprom_fail_safe_data);
  
  #if defined(SERVO)
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
    {
      // Pokud jsou data v EEPROM prázdná (nový procesor), poškozená nebo mimo standardní
      // RC rozsah 1000 až 2000 us, nastavíme výchozí hodnotu na 1500 us
      if (eeprom_fail_safe_data[i] == 65535 || eeprom_fail_safe_data[i] < MIN_CONTROL_VAL ||
          eeprom_fail_safe_data[i] > MAX_CONTROL_VAL) eeprom_fail_safe_data[i] = MID_CONTROL_VAL;
    }
  #endif
}

//*************************
// Nastavit nouzové polohy
//*************************
void set_fail_safe()
{
  // Motory vždy nastavíme na bezpečnou střední hodnotu 1500 us (volnoběh / brzda)
  #if NUM_MOTORS > 0
    for (uint8_t i = 0; i < NUM_MOTORS; i++)
    {
      // Index [NUM_SERVOS + i] posouvá čtení kanálů motorů až za kanály obsazené servy
      rx_data.rc_data[NUM_SERVOS + i] = MID_CONTROL_VAL;
    }
    
    // Okamžitá aktualizace motorů
    motor_control();
  #endif
  
  #if defined(SERVO)
    for (uint8_t i = 0; i < NUM_SERVOS; i++)
    {
      // Nastavíme nouzové polohy serv z EEPROM
      servo[i].writeMicroseconds(eeprom_fail_safe_data[i]);
    }
  #endif
}

//**************************************
// Uložit nouzové polohy serv do EEPROM
//**************************************
void save_fail_safe_eeprom()
{
  #if defined(SERVO)
    // Detekce příznaku Fail-Safe
    if (rx_data.fail_safe_flag == 1)
    {
      // Uložit aktuální hodnoty rc_data do EEPROM pouze jednou
      if (!lock_repeated_writing)
      {
        for (uint8_t i = 0; i < NUM_SERVOS; i++)
        {
          eeprom_fail_safe_data[i] = rx_data.rc_data[i];
        }
        
        // Uložení do EEPROM na adresu 10
        EEPROM.put(EEPROM_ADDRESS, eeprom_fail_safe_data);
        
        // Okamžitý reset hlídačů, aby rádio po 13 ms spánku neztratilo FHSS krok
        sync_loss_timeout = micros(); 
        signal_loss_timeout = millis();
        
        lock_repeated_writing = true; // Uzamknout před opakovaným zápisem do EEPROM
      }
    }
    else lock_repeated_writing = false; // Jakmile tlačítko pustíte, zámek se uvolní pro příští použití
  #endif
}
