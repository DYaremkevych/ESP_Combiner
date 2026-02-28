#pragma once
#include "sbus.h"
#include <EEPROM.h>
#include <AlfredoCRSF.h>
#include <HardwareSerial.h>

#define SERIAL_RX_IN 32
#define SERIAL_TX_IN 14

#define SERIAL_RX_OUT 16
#define SERIAL_TX_OUT 17

#define DEBUG
#define WEBSERVER
#ifdef DEBUG
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#endif

#define EEPROM_SIZE      512
#define INIT_ADR         127 
#define INIT_KEY         101 

#define WIDTH_RANGE      200

#define DEVICE_NAME_ADDR 60
#define UDP_PORT         12345
#define DUMP_SIZE        60

enum Source {none, dji, tx12, dump};

class Combiner {
public:
  Combiner();
  bool            areEqual(const bfs::SbusData &d1, const bfs::SbusData &d2);
  void            read_data();
  void            print_data(const bfs::SbusData &d);
  void            begin();
  bool            combine();
  void            set_dump_data();
  void            modify_sbus_data();
  void            modify_nrsf_data();
  void            set_TX12_switcher_channel(uint8_t channel);
  uint8_t         get_TX12_switcher_channel();
  const int16_t*  get_array_sbus_0() const;
  const int16_t*  get_array_serial() const;
  const int16_t*  get_dump_data() const;
  const int16_t*  get_sent_data() const;
  const int8_t*   get_resp_data() const;
  void            set_dump_data(uint8_t element_number, int16_t element_value);
  void            set_resp_data(uint8_t element_number, int8_t  element_value);
  bool            initiation_EEPROM();
  bool            send_data();
  void            define_new_source();
  void            check_connection();
  void            check_flags();
  uint16_t        get_inversion_flags();
  void            set_inversion_flags(uint16_t inversion_set);
  uint16_t        get_pos_conf();
  void            set_pos_conf(uint16_t p_conf);
  uint16_t        get_spetial_channels();
  void            set_spetial_channels(uint16_t sp_chan);
  uint32_t        get_TX_setings();
  void            set_TX_setings(uint32_t TX_set);
  uint8_t         get_AP_setings();
  void            set_AP_setings(uint8_t  AP_set);
  String          get_Log();
  void            write_to_Log(String message);

private:
  bfs::SbusRx    sbus_0_rx;
  bfs::SbusTx    sbus_0_tx;
  bfs::SbusData  sbus_0_data;
  HardwareSerial crsfSerialIn;
  AlfredoCRSF    crsfIn;
  HardwareSerial crsfSerialOut;
  AlfredoCRSF    crsfOut;
  uint8_t        Max_Channel                       = 16;
  bool           data_sbus_0_init                  = false;
  bool           new_data_0_received               = false;
  Source         signal_source                     = none;
  Source         new_source                        = none;
  bool           new_data_s_received               = false;
  bool           data_serial_init                  = false;
  //bool           spetial_channel_1_old_flag        = false;
  //bool           spetial_channel_2_old_flag        = false;
  uint8_t        channel_TX12_switcher             = 6;
  uint8_t        spetial_channel_1                 = 4;
  //uint8_t        spetial_channel_2                 = 5;
  bool           sbus_0_connected                  = false;
  bool           serial_connected                  = false;
  uint64_t       data_0_received_time              = 0;
  uint64_t       data_s_received_time              = 0;
  int16_t        data_to_send[16]                  = {1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000};    
  int16_t        data_nrsf[16]                     = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  
  int16_t        data_s_bus[16]                    = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};          
  int16_t        mod_data_s_bus[16]                = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
  int16_t        dump_data[16]                     = {992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992, 992};
  int8_t         chan_resp1[16]                    = {1, 2, 3, 4, 5, 6, 7, 8 ,9, 10, 11, 12, 13, 14, 15, 16};
  int8_t         test_value                        = 0;
  uint16_t       inversion_flags                   = 0;
  uint16_t       pos_conf                          = 0;
  uint16_t       spetial_channels                  = 48;
  uint32_t       TX_setings                        = 0;
  uint8_t        AP_setings                        = 1;
  bool           spetial_channels_old_flag[16]     = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 ,0};
  String         log                               = "Log start";
};
