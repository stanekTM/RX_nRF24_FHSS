//*********************
// Inicializace motorů
//*********************
void motor_init()
{
  // Motor / Timer 2
  #if defined(MOTOR_T2)
    // Inicializace - motor stojí
    digitalWrite(PIN_T2_FWD, LOW);
    digitalWrite(PIN_T2_REW, LOW);
    
    // Vynulování registrů plnění (piny 11 a 3)
    OCR2A = 0;
    OCR2B = 0;
    
    // Nastavení předděliče časovače
    set_PWM_prescaler(PIN_T2_FWD, PRESCALER_TIMER2_3_11);
    
    // Propojení pinů s časovačem na 0
    analogWrite(PIN_T2_FWD, 0);
    analogWrite(PIN_T2_REW, 0);
    
    // Nakonec přepneme piny do režimu OUTPUT
    pinMode(PIN_T2_FWD, OUTPUT);
    pinMode(PIN_T2_REW, OUTPUT);
    
    // Celočíselný přepočet z % na rozsah 0 až 255
    reaction_motor_t2 = (REACTION_MOTOR_T2 * 255) / 100;
    max_fwd_motor_t2  = (MAX_FWD_MOTOR_T2 * 255) / 100;
    max_rev_motor_t2  = (MAX_REV_MOTOR_T2 * 255) / 100;
    brake_motor_t2    = (BRAKE_MOTOR_T2 * 255) / 100;
  #endif // Konec MOTOR_T2
  
  // Motor / Timer 1
  #if defined(MOTOR_T1)
    // Inicializace - motor stojí
    digitalWrite(PIN_T1_FWD, LOW);
    digitalWrite(PIN_T1_REW, LOW);
    
    // Vynulování registrů plnění (piny 9 a 10)
    OCR1A = 0;
    OCR1B = 0;
    
    // Nastavení předděliče časovače
    set_PWM_prescaler(PIN_T1_FWD, PRESCALER_TIMER1_9_10);
    
    // Propojení pinů s časovačem na 0
    analogWrite(PIN_T1_FWD, 0);
    analogWrite(PIN_T1_REW, 0);
    
    // Nakonec přepneme piny do režimu OUTPUT
    pinMode(PIN_T1_FWD, OUTPUT);
    pinMode(PIN_T1_REW, OUTPUT);
    
    // Celočíselný přepočet z % na rozsah 0 až 255
    reaction_motor_t1 = (REACTION_MOTOR_T1 * 255) / 100;
    max_fwd_motor_t1  = (MAX_FWD_MOTOR_T1 * 255) / 100;
    max_rev_motor_t1  = (MAX_REV_MOTOR_T1 * 255) / 100;
    brake_motor_t1    = (BRAKE_MOTOR_T1 * 255) / 100;
  #endif // Konec MOTOR_T1
  
  // Motor / Timer 4 (pouze ATmega328PB)
  #if defined(MOTOR_T4)
    // Inicializace - motor stojí
    digitalWrite(PIN_T4_FWD, LOW);
    digitalWrite(PIN_T4_REW, LOW);
    
    // Vynulování registrů plnění (piny 1 a 2)
    OCR4A = 0;
    OCR4B = 0;
    
    // Nastavení předděliče časovače
    set_PWM_prescaler(PIN_T4_FWD, PRESCALER_TIMER4_1_2);
    
    // Propojení pinů s časovačem na 0
    analogWrite(PIN_T4_FWD, 0);
    analogWrite(PIN_T4_REW, 0);
    
    // Nakonec přepneme piny do režimu OUTPUT
    pinMode(PIN_T4_FWD, OUTPUT);
    pinMode(PIN_T4_REW, OUTPUT);
    
    // Celočíselný přepočet z % na rozsah 0 až 255
    reaction_motor_t4 = (REACTION_MOTOR_T4 * 255) / 100;
    max_fwd_motor_t4  = (MAX_FWD_MOTOR_T4 * 255) / 100;
    max_rev_motor_t4  = (MAX_REV_MOTOR_T4 * 255) / 100;
    brake_motor_t4    = (BRAKE_MOTOR_T4 * 255) / 100;
  #endif // Konec MOTOR_T4
}

//*************************************************
// Pomocná funkce pro zápis PWM na konkrétní motor
//*************************************************
void update_single_motor(int16_t target, uint8_t pin_fwd, uint8_t pin_rew, 
                         uint8_t reaction, uint8_t max_fwd, uint8_t max_rev, uint8_t brake)
{
  // Jízda vpřed
  if (target > MID_CONTROL_VAL + DEAD_ZONE)
  {
    int16_t val = map(target, MID_CONTROL_VAL + DEAD_ZONE, MAX_CONTROL_VAL, reaction, max_fwd);
    analogWrite(pin_fwd, constrain(val, reaction, max_fwd));
    digitalWrite(pin_rew, LOW);
  }
  // Jízda vzad
  else if (target < MID_CONTROL_VAL - DEAD_ZONE)
  {
    int16_t val = map(target, MID_CONTROL_VAL - DEAD_ZONE, MIN_CONTROL_VAL, reaction, max_rev);
    analogWrite(pin_rew, constrain(val, reaction, max_rev));
    digitalWrite(pin_fwd, LOW);
  }
  // Volnoběh / Brzda
  else
  {
    analogWrite(pin_fwd, brake);
    analogWrite(pin_rew, brake);
  }
}

//*******************
// Řízení motorů
//*******************
void motor_control()
{
  #if NUM_MOTORS > 0
    // Deklarace cílových proměnných pro aktivní motory
    #if defined(MOTOR_T2)
      int16_t target_motor_t2 = MID_CONTROL_VAL;
    #endif
    #if defined(MOTOR_T1)
      int16_t target_motor_t1 = MID_CONTROL_VAL;
    #endif
    #if defined(MOTOR_T4)
      int16_t target_motor_t4 = MID_CONTROL_VAL;
    #endif
    
    // Bezpečné načtení kanálů motorů posunutých až za serva
    int16_t motor_val_ch0 = rx_data.rc_data[NUM_SERVOS + 0]; // 1. kanál motoru
    //int16_t motor_val_ch1 = rx_data.rc_data[NUM_SERVOS + 1]; // 2. kanál motoru
    int16_t motor_val_ch1 = (NUM_MOTORS > 1) ? rx_data.rc_data[NUM_SERVOS + 1] : MID_CONTROL_VAL; // 2. kanál motoru
    
    //========================
    // Tankový / Arkádový mix
    //========================
    #if defined(MIX_TANK)
      // Převod vstupů na odchylky se znaménkem (-500 až +500)
      int16_t steering = motor_val_ch0 - MID_CONTROL_VAL; // 1. kanál motorů = řízení (doleva / doprava)
      int16_t throttle = motor_val_ch1 - MID_CONTROL_VAL; // 2. kanál motorů = plyn   (vpřed / vzad)
      
      // Výpočet arkádového mixu pro levý a pravý pás
      motor_val_ch0 = MID_CONTROL_VAL + throttle + steering; // Levý pás
      motor_val_ch1 = MID_CONTROL_VAL + throttle - steering; // Pravý pás
    #endif
    
    // Přiřazení hodnot aktivním motorům (první motor dostane motor_val_ch0, druhý motor_val_ch1)
    #if defined(MOTOR_T2)
      target_motor_t2 = motor_val_ch0;
      #if defined(MOTOR_T1)
        target_motor_t1 = motor_val_ch1;
      #elif defined(MOTOR_T4)
        target_motor_t4 = motor_val_ch1;
      #endif
    #elif defined(MOTOR_T1)
      target_motor_t1 = motor_val_ch0;
      #if defined(MOTOR_T4)
        target_motor_t4 = motor_val_ch1;
      #endif
    #elif defined(MOTOR_T4)
      target_motor_t4 = motor_val_ch0;
    #endif
    
    //====================================
    // Samotná aktualizace výstupů motorů
    //====================================
    #if defined(MOTOR_T2)
      update_single_motor(target_motor_t2, PIN_T2_FWD, PIN_T2_REW, reaction_motor_t2, max_fwd_motor_t2, max_rev_motor_t2, brake_motor_t2);
    #endif
    #if defined(MOTOR_T1)
      update_single_motor(target_motor_t1, PIN_T1_FWD, PIN_T1_REW, reaction_motor_t1, max_fwd_motor_t1, max_rev_motor_t1, brake_motor_t1);
    #endif
    #if defined(MOTOR_T4)
      update_single_motor(target_motor_t4, PIN_T4_FWD, PIN_T4_REW, reaction_motor_t4, max_fwd_motor_t4, max_rev_motor_t4, brake_motor_t4);
    #endif
  #endif // Konec NUM_MOTORS > 0
}



  
  
  
  
  
  
  //======================
  // Motor / Timer 2
  //======================
  /*#if defined(MOTOR_T2)
    int16_t val_motor_t2 = 0;
    
    // Jízda vpřed
    if (target_motor_t2 > MID_CONTROL_VAL + DEAD_ZONE)
    {
      val_motor_t2 = map(target_motor_t2, MID_CONTROL_VAL + DEAD_ZONE, MAX_CONTROL_VAL, reaction_motor_t2, max_fwd_motor_t2);
      val_motor_t2 = constrain(val_motor_t2, reaction_motor_t2, max_fwd_motor_t2);
      analogWrite(PIN_T2_FWD, val_motor_t2);
      digitalWrite(PIN_T2_REW, LOW);
    }
    // Jízda vzad
    else if (target_motor_t2 < MID_CONTROL_VAL - DEAD_ZONE)
    {
      val_motor_t2 = map(target_motor_t2, MID_CONTROL_VAL - DEAD_ZONE, MIN_CONTROL_VAL, reaction_motor_t2, max_rev_motor_t2);
      val_motor_t2 = constrain(val_motor_t2, reaction_motor_t2, max_rev_motor_t2);
      analogWrite(PIN_T2_REW, val_motor_t2);
      digitalWrite(PIN_T2_FWD, LOW);
    }
    // Volnoběh / Brzda
    else
    {
      analogWrite(PIN_T2_FWD, brake_motor_t2);
      analogWrite(PIN_T2_REW, brake_motor_t2);
    }
  #endif // Konec MOTOR_T2
  
  //====================
  // Motor / Timer 1
  //====================
  #if defined(MOTOR_T1)
    int16_t val_motor_t1 = 0;
    
    // Jízda vpřed
    if (target_motor_t1 > MID_CONTROL_VAL + DEAD_ZONE)
    {
      val_motor_t1 = map(target_motor_t1, MID_CONTROL_VAL + DEAD_ZONE, MAX_CONTROL_VAL, reaction_motor_t1, max_fwd_motor_t1);
      val_motor_t1 = constrain(val_motor_t1, reaction_motor_t1, max_fwd_motor_t1);
      analogWrite(PIN_T1_FWD, val_motor_t1);
      digitalWrite(PIN_T1_REW, LOW);
    }
    // Jízda vzad
    else if (target_motor_t1 < MID_CONTROL_VAL - DEAD_ZONE)
    {
      val_motor_t1 = map(target_motor_t1, MID_CONTROL_VAL - DEAD_ZONE, MIN_CONTROL_VAL, reaction_motor_t1, max_rev_motor_t1);
      val_motor_t1 = constrain(val_motor_t1, reaction_motor_t1, max_rev_motor_t1);
      analogWrite(PIN_T1_REW, val_motor_t1);
      digitalWrite(PIN_T1_FWD, LOW);
    }
    // Volnoběh / Brzda
    else
    {
      analogWrite(PIN_T1_FWD, brake_motor_t1);
      analogWrite(PIN_T1_REW, brake_motor_t1);
    }
  #endif // Konec MOTOR_T1
  
  //=====================================
  // Motor / Timer 4 (pouze ATmega328PB)
  //=====================================
  #if defined(MOTOR_T4)
    int16_t val_motor_t4 = 0;
    
    // Jízda vpřed
    if (target_motor_t4 > MID_CONTROL_VAL + DEAD_ZONE)
    {
      val_motor_t4 = map(target_motor_t4, MID_CONTROL_VAL + DEAD_ZONE, MAX_CONTROL_VAL, reaction_motor_t4, max_fwd_motor_t4);
      val_motor_t4 = constrain(val_motor_t4, reaction_motor_t4, max_fwd_motor_t4);
      analogWrite(PIN_T4_FWD, val_motor_t4);
      digitalWrite(PIN_T4_REW, LOW);
    }
    // Jízda vzad
    else if (target_motor_t4 < MID_CONTROL_VAL - DEAD_ZONE)
    {
      val_motor_t4 = map(target_motor_t4, MID_CONTROL_VAL - DEAD_ZONE, MIN_CONTROL_VAL, reaction_motor_t4, max_rev_motor_t4);
      val_motor_t4 = constrain(val_motor_t4, reaction_motor_t4, max_rev_motor_t4);
      analogWrite(PIN_T4_REW, val_motor_t4);
      digitalWrite(PIN_T4_FWD, LOW);
    }
    // Volnoběh / Brzda
    else
    {
      analogWrite(PIN_T4_FWD, brake_motor_t4);
      analogWrite(PIN_T4_REW, brake_motor_t4);
    }
  #endif // Konec MOTOR_T4
}*/
