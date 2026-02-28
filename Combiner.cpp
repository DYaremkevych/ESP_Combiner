#include "Combiner.h"

bool     aprox_eq(int16_t val1, int16_t val2, int16_t delta = WIDTH_RANGE) {
  return abs(val1 - val2) < delta;
}

uint16_t power_of_two(uint8_t power) {
  if (power >= 16) {return 0;}
  return power == 0 ? 1 : 2 * power_of_two(power - 1);
}

Combiner::Combiner()
  : sbus_0_rx(&Serial, 3, 1, true),  
    sbus_0_tx(&Serial, 3, 1, true),
    crsfSerialIn(1),
    crsfSerialOut(2)
{
  //sbus_0_rx.Begin();
  //sbus_0_tx.Begin();
  //sbus_1_rx.Begin();

}

void    Combiner::begin() {
  /*initializing 2 crsfSerials, 1 sbus and EEPROM*/
  sbus_0_rx.Begin();
  sbus_0_tx.Begin();
  crsfSerialIn.begin (CRSF_BAUDRATE, SERIAL_8N1, SERIAL_RX_IN,  SERIAL_TX_IN);
  crsfSerialOut.begin(CRSF_BAUDRATE, SERIAL_8N1, SERIAL_RX_OUT, SERIAL_TX_OUT);
  crsfIn.begin(crsfSerialIn);
  crsfOut.begin(crsfSerialOut);
  this->initiation_EEPROM();
}

bool    Combiner::areEqual(const bfs::SbusData &d1, const bfs::SbusData &d2) {
  /*Comparing sbus packets*/
  for (int i = 0; i < bfs::SbusData::NUM_CH; i++) {
        if (d1.ch[i] != d2.ch[i]) {
            return false;
        }
    }
    return (d1.lost_frame == d2.lost_frame) && (d1.failsafe == d2.failsafe);
}

bool    Combiner::initiation_EEPROM() {
  if (!EEPROM.begin(EEPROM_SIZE)) {
    DEBUG_PRINT("Error EEPROM");
    return false;
  }
  if (EEPROM.read(INIT_ADR) != INIT_KEY) {
    /*changing EEPROM data with new key*/
    uint16_t address = 0;
    EEPROM.put(INIT_ADR, INIT_KEY);
    /*0 byte - TX12_switcher*/
    EEPROM.put(address, channel_TX12_switcher);
    address += sizeof(channel_TX12_switcher);
    /*1-32 byte - dump_data array */
    for (int i = 0; i < 16; i++) {
      EEPROM.put(address, dump_data[i]);
      address += sizeof(int16_t);
    }
    /*33-48 byte - chan_resp array */
    for (int i = 0; i < 16; i++) {
      EEPROM.put(address, chan_resp1[i]);
      address += sizeof(int8_t);
    }
    /*49-50 - inversion value*/
    EEPROM.put(49, inversion_flags);
    /*51-52 - pos configuration value*/
    EEPROM.put(51, pos_conf);
    /*53-54 - spetial channels value*/
    EEPROM.put(53, spetial_channels);
    /*55-58 - TX setings*/
    EEPROM.put(55, TX_setings);
    /*59    - AP setings*/
    EEPROM.put(59, AP_setings);

    uint32_t chipId = 0;
    char init_name[17];
    for (int i = 0; i < 17; i = i + 8) {chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;}
    itoa(chipId, init_name, 10);
    for (int i = 0; i < 16; i++) {EEPROM.write(DEVICE_NAME_ADDR + i, init_name[i]);}

    if (EEPROM.commit()) {DEBUG_PRINTLN("EEPROM DATA HAS BEEN WRITTEN"); return true;}
    else {DEBUG_PRINTLN("SOME EEPROM ERRORS"); return false;}
  } 
  else {
    uint16_t address = 0;
    EEPROM.get(address, channel_TX12_switcher);
    DEBUG_PRINT("Initial slider cahnnel: ");
    DEBUG_PRINTLN(channel_TX12_switcher);
    this->write_to_Log("Initial switcher channel: " + String(channel_TX12_switcher));
    address += sizeof(channel_TX12_switcher);
    String temp = "Initial dump: ";
    for (int i = 0; i < 16; i++) {
      EEPROM.get(address, dump_data[i]);
      address += sizeof(int16_t);
      temp += String(dump_data[i]);
      temp += i == 15 ? ";" : ", "; 
    }
    this->write_to_Log(temp);
    temp = "Initial confirmities: ";
    for (int i = 0; i < 16; i++) {
      EEPROM.get(address, chan_resp1[i]);
      address += sizeof(int8_t);
      temp += String(chan_resp1[i]);
      temp += i == 15 ? ";" : ", "; 
    }
    this->write_to_Log(temp);
    EEPROM.get(49, inversion_flags);
    DEBUG_PRINT("INVERSION: ");
    DEBUG_PRINTLN(inversion_flags);
    this->write_to_Log("Inversion: " + String(inversion_flags));
    EEPROM.get(51, pos_conf);
    this->write_to_Log("Position conf: " + String(pos_conf));
    EEPROM.get(53, spetial_channels);
    this->write_to_Log("Special channels: " + String(spetial_channels));
    EEPROM.get(55, TX_setings);
    this->write_to_Log("TX setings: " + String(TX_setings));
    EEPROM.get(59, AP_setings);
    this->write_to_Log("AP : " + String(AP_setings ? "On" : "Off"));
  }
  return true;
}

void    Combiner::read_data() {
  if(sbus_0_rx.Read()) {
    sbus_0_connected = true;
    data_0_received_time = millis();
    if (!data_sbus_0_init) {data_sbus_0_init = true;}    
    sbus_0_data = sbus_0_rx.data();
    for (int i = 0; i < Max_Channel; i++) {
      //if (inversion_flags & (1 << i)) {data_s_bus[i] = map(sbus_0_data.ch[i], 192, 1792, 2000, 1000);}
      //else {data_s_bus[i] = map(sbus_0_data.ch[i], 192, 1792, 1000, 2000);}
      //if ((i >= 6) && (i <= 8) && (aprox_eq(data_s_bus[i], 1500))) {data_s_bus[i] = 1000;}
      data_s_bus[i] = sbus_0_data.ch[i];
    }
    this->modify_sbus_data();
  }
  crsfIn.update();
  if (crsfIn.isLinkUp()){
    serial_connected = true;
    data_s_received_time = millis();
    if (!data_serial_init) {data_serial_init = true;}
    for (int i = 0; i < Max_Channel; i++) {data_nrsf[i] = crsfIn.getChannel(i + 1);}
    this->modify_nrsf_data();
  }
}

void    Combiner::modify_sbus_data() {
  //int16_t mod_data_s_bus[16];
  for (int i = 0; i < Max_Channel; i++) {
    if (inversion_flags & (1 << i)) {data_s_bus[i] = map(data_s_bus[i], 192, 1792, 2000, 1000);  }
    else                            {data_s_bus[i] = map(data_s_bus[i], 192, 1792, 1000, 2000);  }
    if (pos_conf & (1 << i))        {data_s_bus[i] = data_s_bus[i] <= 1700 ? 1000 : 2000;}
  }
  for (int i = 0; i < Max_Channel; i++) {
    mod_data_s_bus[i] = data_s_bus[chan_resp1[i] - 1];
  }
}

void    Combiner::modify_nrsf_data() {
  for (int i = 0; i < Max_Channel; i++) {
    if (((TX_setings >> (2 * i)) & 0x03) == 1) {
      //data_nrsf[14] = 2;
      if (data_nrsf[i] < 1250) {data_nrsf[i] = 1000;}
      else                     {data_nrsf[i] = data_nrsf[i] < 1750 ? 1500 : 2000;}
    }
    if (((TX_setings >> (2 * i)) & 0x03) == 2) {data_nrsf[i] = data_nrsf[i] < 1750 ? 1000 : 2000; /*data_nrsf[14] = 3;*/}
  }
}

void    Combiner::set_dump_data() {
  //DEBUG_PRINTLN("===SETTING DUMB DATA===");
  for (int i = 0; i < Max_Channel; i++) {data_to_send[i] = dump_data[i];}
}

void    Combiner::check_connection() {
  this->read_data();
  if (millis() - data_0_received_time > 2000) {sbus_0_connected = false;}
  if (millis() - data_s_received_time > 2000) {serial_connected = false;}
}

void    Combiner::define_new_source() {
  this->check_connection();
  if ((!data_sbus_0_init) && (!data_serial_init)) {new_source = none;  return;}
  if (!data_serial_init) {new_source = sbus_0_connected ? dji  : dump; return;}
  if (!data_sbus_0_init) {new_source = serial_connected ? tx12 : dump; return;}
  if ((!sbus_0_connected) && (!serial_connected)) {new_source =  dump; return;}
  if  (!sbus_0_connected)                         {new_source =  tx12; return;}
  if  (!serial_connected)                         {new_source =  dji;  return;}
  if (aprox_eq(crsfIn.getChannel(channel_TX12_switcher + 1), 1000)) {new_source =  tx12; test_value = 10; return;}
  if (aprox_eq(crsfIn.getChannel(channel_TX12_switcher + 1), 2000)) {new_source =  dji;  test_value = 9; return;}
}

void    Combiner::check_flags() {
  this->define_new_source();
  if ((new_source != signal_source)) {
    /*if (signal_source != none) {
      spetial_channel_1_old_flag = true;
      spetial_channel_2_old_flag = true;
    }*/
    for (int i = 0; i < Max_Channel; i++) {
      if (spetial_channels & (1 << i)) {spetial_channels_old_flag[i] = true;}
    }
    signal_source = new_source;
  }
}

bool    Combiner::combine() {
  this->check_flags();

  if (signal_source == none) {return false;}
  for (int i = 0; i < Max_Channel; i++) {
    if ((spetial_channels & (1 << i)) && (spetial_channels_old_flag[i])) {
      if ((signal_source ==  dji) && (aprox_eq(mod_data_s_bus[i], data_to_send[i])))                                   {spetial_channels_old_flag[i] = false;}
      if ((signal_source == tx12) && (aprox_eq(data_nrsf[i],      data_to_send[i])))                                   {spetial_channels_old_flag[i] = false;}
      if ((signal_source == dump) && (aprox_eq(dump_data[i],      data_to_send[i])))                                   {spetial_channels_old_flag[i] = false;}
      if ((i == spetial_channel_1) &&(signal_source == tx12) && (aprox_eq(data_nrsf[i] - 250,  data_to_send[i], 300))) {spetial_channels_old_flag[i] = false;}
      continue;
    }
    /*if ((i == spetial_channel_1) && (spetial_channel_1_old_flag)) {
      if ((signal_source ==  dji) && (aprox_eq(mod_data_s_bus[i], data_to_send[i])))                        {spetial_channel_1_old_flag = false;}
      if ((signal_source == tx12) && (aprox_eq(data_nrsf[i] - 250,  data_to_send[i], 300)))                 {spetial_channel_1_old_flag = false;}
      if ((signal_source == dump) && (aprox_eq(dump_data[i],  data_to_send[i])))                            {spetial_channel_1_old_flag = false;}
      continue;
    }
    if ((i == spetial_channel_2) && (spetial_channel_2_old_flag)) {
      if ((signal_source ==  dji) && (aprox_eq(mod_data_s_bus[i], data_to_send[i])))                            {spetial_channel_2_old_flag = false;}
      if ((signal_source == tx12) && (aprox_eq(data_nrsf[i],      data_to_send[i])))                            {spetial_channel_2_old_flag = false;}
      if ((signal_source == dump) && (aprox_eq(dump_data[i],      data_to_send[i])))                            {spetial_channel_2_old_flag = false;}
      continue;
    }*/
    if (signal_source ==  dji) {
      if (chan_resp1[i] <= 9)  {data_to_send[i] = mod_data_s_bus[i];}
      else {
        if (serial_connected) {data_to_send[i] = data_nrsf[i];}
      }
    }
    if (signal_source == tx12) {data_to_send[i] = data_nrsf[i];}
    if (signal_source == dump) {data_to_send[i] = dump_data[i];} 
    if (data_to_send[i] == 0)  {data_to_send[i] = dump_data[i];}
  }
  //data_to_send[15] = pos_conf;
  return true;
}

bool    Combiner::send_data() {
  if (!this->combine()) {return false;}
  crsf_channels_t crsfChannels = { 0 };
  crsfChannels.ch0  = map(data_to_send[0], 1505, 2130, 1000, 2000);
  crsfChannels.ch1  = map(data_to_send[1], 1505, 2130, 1000, 2000);
  crsfChannels.ch2  = map(data_to_send[2], 1505, 2130, 1000, 2000);
  crsfChannels.ch3  = map(data_to_send[3], 1505, 2130, 1000, 2000);
  crsfChannels.ch4  = map(data_to_send[4], 1505, 2130, 1000, 2000);
  crsfChannels.ch5  = map(data_to_send[5], 1505, 2130, 1000, 2000);
  crsfChannels.ch6  = map(data_to_send[6], 1505, 2130, 1000, 2000);
  crsfChannels.ch7  = map(data_to_send[7], 1505, 2130, 1000, 2000);
  crsfChannels.ch8  = map(data_to_send[8], 1505, 2130, 1000, 2000);
  crsfChannels.ch9  = map(data_to_send[9], 1505, 2130, 1000, 2000);
  crsfChannels.ch10 = map(data_to_send[10], 1505, 2130, 1000, 2000);
  crsfChannels.ch11 = map(data_to_send[11], 1505, 2130, 1000, 2000);
  crsfChannels.ch12 = map(data_to_send[12], 1505, 2130, 1000, 2000);
  crsfChannels.ch13 = map(data_to_send[13], 1505, 2130, 1000, 2000);
  crsfChannels.ch14 = map(data_to_send[14], 1505, 2130, 1000, 2000);
  crsfChannels.ch15 = map(data_to_send[15], 1505, 2130, 1000, 2000);
  crsfOut.writePacket(CRSF_SYNC_BYTE, CRSF_FRAMETYPE_RC_CHANNELS_PACKED, &crsfChannels, sizeof(crsfChannels));
  return true;
}

void     Combiner::set_TX12_switcher_channel(uint8_t channel) {
  channel_TX12_switcher = channel;
}

uint8_t  Combiner::get_TX12_switcher_channel() {return channel_TX12_switcher;}

const int16_t* Combiner::get_array_sbus_0() const {return data_s_bus;}

const int16_t* Combiner::get_array_serial() const {return data_nrsf;}

const int16_t* Combiner::get_dump_data() const {return dump_data;}

const int8_t*  Combiner::get_resp_data() const {return chan_resp1;}

const int16_t* Combiner::get_sent_data() const {return data_to_send;}

void           Combiner::set_dump_data(uint8_t element_number, int16_t element_value) {
  if (element_number < 16) {dump_data[element_number] = element_value;}
}

void            Combiner::set_resp_data(uint8_t element_number, int8_t element_value) {
  if (element_number < 16) {chan_resp1[element_number] = element_value;}
}

void            Combiner::set_inversion_flags(uint16_t inversion_set) {
  inversion_flags = inversion_set;
}

uint16_t        Combiner::get_inversion_flags() {
  return inversion_flags;
}

void            Combiner::set_pos_conf(uint16_t p_conf) {
  pos_conf = p_conf;
}

uint16_t        Combiner::get_pos_conf() {
  return pos_conf;
}

uint16_t        Combiner::get_spetial_channels() {
  return spetial_channels;
}

void            Combiner::set_spetial_channels(uint16_t sp_chan) {
  spetial_channels = sp_chan;
}

uint32_t        Combiner::get_TX_setings() {
  return TX_setings;
}

void            Combiner::set_TX_setings(uint32_t TX_set) {
  TX_setings = TX_set;
}

uint8_t         Combiner::get_AP_setings() {
  return AP_setings;
}

void            Combiner::set_AP_setings(uint8_t AP_set) {
  AP_setings = AP_set;
}

String          Combiner::get_Log() {
  return log;
}

void Combiner::write_to_Log(String message) {
  log +=" | \n";
  log += message;

  if (log.length() > 1024) {
    log = log.substring(log.length() - 1024);
  }
}