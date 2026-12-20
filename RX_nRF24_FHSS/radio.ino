//*****************************
// Inicializace ovladače rádia
//*****************************
void radio_init()
{
  radio.begin();
  radio.setPALevel(RF24_PA_MIN); // Pro testy na stole stačí minimální výkon
  radio.setDataRate(RF24_1MBPS); // Přenosová rychlost 1 Mbps (pro podporu novější generace nRF52)
  
  radio.setAutoAck(true); // Zapnutí automatického hardwarového potvrzování příjmu paketů
  radio.setPayloadSize(sizeof(rx_data)); // Nastavuje základní / maximální délku vaší letové struktury
  
  radio.enableDynamicPayloads(); // Povolení automatického přizpůsobení délky paketů
  radio.enableAckPayload(); // Zapnutí funkce přibalování telemetrie do potvrzovacích ACK paketů
  
  radio.setCRCLength(RF24_CRC_16); // 16 bitový kontrolní součet pro vysokou odolnost proti rušení
  
  radio.openReadingPipe(1, rf_address); // Otevíráme Pipe 1 pro příjem dat (sjednoceno s parametrem writeAckPayload)
  
  radio.setChannel(rf_channels[fhss_index]); // Nastavení startovního RF kanálu z FHSS tabulky
  
  radio.writeAckPayload(1, &tx_telemetry_data, sizeof(tx_telemetry_data)); // Přednabití telemetrie na Pipe 1
  radio.startListening(); // Přepnutí do režimu příjmu
}

//**************************************
// Příjem a vysílaní telemetrických dat
//**************************************
void manage_rf_link()
{
  static bool signal_was_lost = false; // Hlídá stav výpadku signálu
  
  // SCÉNÁŘ A: Data v pořádku dorazila
  if (radio.available())
  {
    // Zjistí skutečnou délku příchozího paketu v bajtech
    uint8_t payload_size = radio.getDynamicPayloadSize();
    
    // Pojistka: Přijmeme pouze paket, který přesně odpovídá nebo se vejde do struktury rx_data
    if (payload_size > 0 && payload_size <= sizeof(rx_data))
    {
      // Stahujeme ze vzduchu přesnou reálnou délku paketu
      radio.read(&rx_data, payload_size);
      
      packet_counter++; // Započítáme úspěšný paket do výpočtu RSSI
      
      // Reset hlídačů ztráty synchronizace a signálu na aktuální čas
      sync_loss_timeout = micros(); 
      signal_loss_timeout = millis();
      
      signal_was_lost = false; // Signál je platný a zpět
      
      // Okamžitá aktualizace serv a motorů podle nově přijatých dat
      servo_control();
      motor_control();
    }
    else
    {
      // Pokud dorazila poškozená nebo příliš velká data, vyprázdníme přijímací buffer rádia
      radio.flush_rx();
    }
    
    // Příprava čerstvé telemetrie pro další potvrzovací ACK paket na Pipe 1
    radio.writeAckPayload(1, &tx_telemetry_data, sizeof(tx_telemetry_data));
    
    // Synchronní FHSS krok na další RF kanál v tabulce
    fhss_index = (fhss_index + 1) % 4; // Posun indexu RF kanálu
    radio.setChannel(rf_channels[fhss_index]); // Nastavení RF kanálu na novou frekvenci
    
    radio.startListening(); // Zapne příjem na novém FHSS kanálu čistě a bez parametrů (doporučeno pro klony)
  }
  // SCÉNÁŘ B: Ztráta synchronizace (uplynulo více než 6 ms bez dat) spustí nouzové hledání
  else if (micros() - sync_loss_timeout >= SYNC_LOSS)
  {
    // Rychlé nouzové asynchronní skenování RF kanálů každé 4.5 ms, aby se synchronizoval s krokem vysílače
    if (micros() - emergency_timer >= EMERGENCY_HOP)
    {
      emergency_timer = micros(); // Reset časovače nouzového skoku
      
      // Rychle skáčeme na další RF kanál za účelem synchronizace vysílače
      fhss_index = (fhss_index + 1) % 4; // Posun indexu RF kanálu
      radio.setChannel(rf_channels[fhss_index]); // Nastavení RF kanálu na novou frekvenci
      
      radio.startListening(); // Zapne nouzový příjem čistě a bez parametrů (doporučeno pro klony)
    }
  }
  
  // SCÉNÁŘ C: Aktivace Fail-Safe (uplynulo více než 400 ms bez dat, pro rychlé zastavení motorů)
  if (millis() - signal_loss_timeout >= 400)
  {
    // Nastavíme Fail-Safe pouze jednou při vzniku výpadku
    if (!signal_was_lost)
    {
      signal_was_lost = true; // Poznamenáme si, že došlo k výpadku signálu
      
      set_fail_safe(); // Nastavit nouzové polohy
      
      tx_telemetry_data.rssi = 0; // Při totálním výpadku signálu vynulujeme
      filtered_rssi = 0;          // Vynulujeme filtr, aby po obnovení signálu začal načisto
    }
    
    blink(PIN_LED, 100); // Krizový stav: LED bliká rychle (0.1 s)
  }
  else if (low_batt_flag) blink(PIN_LED, 300); // Vybitá baterie A1 nebo A2: LED bliká (0.3 s)
  else if (rx_data.fail_safe_flag == 1) blink(PIN_LED, 500); // Ukládání Fail-Safe: LED bliká (0.5 s)
  else digitalWrite(PIN_LED, HIGH); // Normální provoz: LED trvale svítí
}

//*****************************
// Měření kvality signálu RSSI
//*****************************
void calculate_rssi_link()
{
  // Každých 650 ms odpovídá 100 očekávaným paketům
  if (millis() - rssi_timer >= 650)
  {
    rssi_timer = millis(); // Reset časovače
    
    // Pojistka proti překročení 100 %
    if (packet_counter > 100) packet_counter = 100;
    
    // Rychlý EMA filtr (váha 3/4 stará + 1/4 nová) pouze zklidní ostré skoky bez zpoždění reakce
    if (filtered_rssi == 0) filtered_rssi = packet_counter;
    // Přičtení + 3 před posunem >> 2 zajistí, že se filtr při plném signálu vyšplhá až na čistých 100 %
    else filtered_rssi = ((filtered_rssi * 3) + packet_counter + 3) >> 2;
    
    // Počet úspěšně přijatých paketů (0–100) udává přímo kvalitu signálu v procentech
    tx_telemetry_data.rssi = (uint8_t)filtered_rssi; // Zápis vyhlazeného RSSI do telemetrie zpětné vazby
    
    //tx_telemetry_data.rssi = packet_counter; // Zápis nevyhlazeného RSSI do telemetrie zpětné vazby
    
    packet_counter = 0; // Vynulování počítadla pro další měřicí cyklus
  }
}
