#include "Combiner.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>


Combiner ESP_Combiner;

char* ssid1 = "ESP_MASTER_AP";
char* password1 = "";
IPAddress ipMaster(192, 168, 4, 1);

//const char* apSSID = "Dobrogo Vechora";
//const char* apPassword = "";

char deviceName[17] = "ESP-FPV";

/*IPAddress local_ip(192,168,1,1);
IPAddress staticIP1(192, 168, 31, 84);
IPAddress staticIP2(192, 168, 1, 84);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);*/

uint64_t last_time_checked_switcher = 0;
uint64_t last_time_had_client       = 0;

bool     Turn_off_WIFI_completely   = false;

WiFiUDP udp;
WebServer server(80);

const int16_t* serial_data    = nullptr; 
const int16_t* sbus_0_data    = nullptr;
const int16_t* sent_data      = nullptr;
const int16_t* dump_data      = ESP_Combiner.get_dump_data();
const int8_t*  resp_data      = ESP_Combiner.get_resp_data();
uint8_t        new_channel    = ESP_Combiner.get_TX12_switcher_channel();
uint16_t       inv_flags      = ESP_Combiner.get_inversion_flags();
uint16_t       conf_flags     = ESP_Combiner.get_pos_conf();
uint16_t       sp_channels    = ESP_Combiner.get_spetial_channels();
uint32_t       TX_setings     = ESP_Combiner.get_TX_setings();
uint8_t        AP_setings     = ESP_Combiner.get_AP_setings();

bool           WiFi_turned_on = true;
bool           AP_Connected   = false;
const int      sendInterval   = 5000;
unsigned long  lastSendTime   = 0;

/*uint8_t        switch_channel = ESP_Combiner.get_SIYI_slider_channel();
uint16_t       nc_siyi        = ESP_Combiner.get_nc_siyi_time();
uint16_t       nc_dji         = ESP_Combiner.get_nc_dji_time(); */        

void handleRoot() {
  String html = "<!DOCTYPE html>"
                "<html>"
                "<head>"
                "<title>" + String(deviceName) + "</title>"
                "<style>"
                "body { margin: 0; padding: 0; font-family: Arial, sans-serif; position: relative; }"
                "h1 { text-align: center; margin-top: 20px; }"
                ".button { position: absolute; padding: 2px 2px; font-size: 12px; cursor: pointer; border: none; border-radius: 5px; }"
                ".pressed { background-color: green; color: white; }"
                ".released { background-color: gray; color: white; }"
                ".table-box { position: absolute; width: 200px; margin: 5px auto; background-color: lightblue; padding: 20px; border: 2px solid black; border-radius: 10px; }"
                "table { width: 100%; border-collapse: collapse; }"
                "th, td { border: 1px solid black; padding: 2px; font-size: 12px; text-align: center; }"
                "th { background-color: #ccc; }"
                "td.dynamic { background-color: #f9f9f9; }"
                "#channelInput { position: absolute; top: 150px; left: 50px; padding: 2px; font-size: 12px; }"
                "#sendChannelButton { position: absolute; top: 175px; left: 50px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#textLine1 { position: absolute; top:  50px; left:   50px; font-size: 18px; color: darkblue; }"
                "#textLine2 { position: absolute; top: 120px; left:   50px; font-size: 14px; color: darkblue; }"
                "#textLine4 { position: absolute; top:  50px; left:  450px; font-size: 18px; color: darkblue; }"
                "#textLine6 { position: absolute; top: 330px; left: 1300px; font-size: 18px; color: darkblue; }"
                "#textLine7 { position: absolute; top: 330px; left:  750px; font-size: 18px; color: darkblue; }"
                "#textLine8 { position: absolute; top: 330px; left: 1450px; font-size: 18px; color: darkblue; }"
                "#dump0Input      { position: absolute; top: 383.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump1Input      { position: absolute; top: 401.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump2Input      { position: absolute; top: 420.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump3Input      { position: absolute; top: 438.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump4Input      { position: absolute; top: 457.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump5Input      { position: absolute; top: 475.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump6Input      { position: absolute; top: 494.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump7Input      { position: absolute; top: 512.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump8Input      { position: absolute; top: 531.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump9Input      { position: absolute; top: 549.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump10Input     { position: absolute; top: 568.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump11Input     { position: absolute; top: 586.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump12Input     { position: absolute; top: 605.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump13Input     { position: absolute; top: 623.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump14Input     { position: absolute; top: 641.0px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#dump15Input     { position: absolute; top: 659.5px; left: 1300px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#sendDumpButton  { position: absolute; top: 710px; left: 1300px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"

                "#resp0Input      { position: absolute; top: 383.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp1Input      { position: absolute; top: 401.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp2Input      { position: absolute; top: 420.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp3Input      { position: absolute; top: 438.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp4Input      { position: absolute; top: 457.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp5Input      { position: absolute; top: 475.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp6Input      { position: absolute; top: 494.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp7Input      { position: absolute; top: 512.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp8Input      { position: absolute; top: 531.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp9Input      { position: absolute; top: 549.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp10Input     { position: absolute; top: 568.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp11Input     { position: absolute; top: 586.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp12Input     { position: absolute; top: 605.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp13Input     { position: absolute; top: 623.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp14Input     { position: absolute; top: 641.0px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#resp15Input     { position: absolute; top: 659.5px; left: 750px; padding: 2px; font-size: 11px; width: 50px; height: 10px;}"
                "#sendRespButton  { position: absolute; top: 710px; left: 750px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"


                "#CB0Input    { position: absolute; top: 383.0px; left: 870px;}"
                "#CB1Input    { position: absolute; top: 401.5px; left: 870px;}"
                "#CB2Input    { position: absolute; top: 420.0px; left: 870px;}"
                "#CB3Input    { position: absolute; top: 438.5px; left: 870px;}"
                "#CB4Input    { position: absolute; top: 457.0px; left: 870px;}"
                "#CB5Input    { position: absolute; top: 475.5px; left: 870px;}"
                "#CB6Input    { position: absolute; top: 494.0px; left: 870px;}"
                "#CB7Input    { position: absolute; top: 512.5px; left: 870px;}"
                "#CB8Input    { position: absolute; top: 531.0px; left: 870px;}"
                "#CB9Input    { position: absolute; top: 549.5px; left: 870px;}"
                "#CB10Input   { position: absolute; top: 568.0px; left: 870px;}"
                "#CB11Input   { position: absolute; top: 586.5px; left: 870px;}"
                "#CB12Input   { position: absolute; top: 605.0px; left: 870px;}"
                "#CB13Input   { position: absolute; top: 623.5px; left: 870px;}"
                "#CB14Input   { position: absolute; top: 641.0px; left: 870px;}"
                "#CB15Input   { position: absolute; top: 659.5px; left: 870px;}"

                "#CA0Input    { position: absolute; top: 383.0px; left: 950px;}"
                "#CA1Input    { position: absolute; top: 401.5px; left: 950px;}"
                "#CA2Input    { position: absolute; top: 420.0px; left: 950px;}"
                "#CA3Input    { position: absolute; top: 438.5px; left: 950px;}"
                "#CA4Input    { position: absolute; top: 457.0px; left: 950px;}"
                "#CA5Input    { position: absolute; top: 475.5px; left: 950px;}"
                "#CA6Input    { position: absolute; top: 494.0px; left: 950px;}"
                "#CA7Input    { position: absolute; top: 512.5px; left: 950px;}"
                "#CA8Input    { position: absolute; top: 531.0px; left: 950px;}"
                "#CA9Input    { position: absolute; top: 549.5px; left: 950px;}"
                "#CA10Input   { position: absolute; top: 568.0px; left: 950px;}"
                "#CA11Input   { position: absolute; top: 586.5px; left: 950px;}"
                "#CA12Input   { position: absolute; top: 605.0px; left: 950px;}"
                "#CA13Input   { position: absolute; top: 623.5px; left: 950px;}"
                "#CA14Input   { position: absolute; top: 641.0px; left: 950px;}"
                "#CA15Input   { position: absolute; top: 659.5px; left: 950px;}"

                "#CC0Input    { position: absolute; top: 383.0px; left: 1450px;}"
                "#CC1Input    { position: absolute; top: 401.5px; left: 1450px;}"
                "#CC2Input    { position: absolute; top: 420.0px; left: 1450px;}"
                "#CC3Input    { position: absolute; top: 438.5px; left: 1450px;}"
                "#CC4Input    { position: absolute; top: 457.0px; left: 1450px;}"
                "#CC5Input    { position: absolute; top: 475.5px; left: 1450px;}"
                "#CC6Input    { position: absolute; top: 494.0px; left: 1450px;}"
                "#CC7Input    { position: absolute; top: 512.5px; left: 1450px;}"
                "#CC8Input    { position: absolute; top: 531.0px; left: 1450px;}"
                "#CC9Input    { position: absolute; top: 549.5px; left: 1450px;}"
                "#CC10Input   { position: absolute; top: 568.0px; left: 1450px;}"
                "#CC11Input   { position: absolute; top: 586.5px; left: 1450px;}"
                "#CC12Input   { position: absolute; top: 605.0px; left: 1450px;}"
                "#CC13Input   { position: absolute; top: 623.5px; left: 1450px;}"
                "#CC14Input   { position: absolute; top: 641.0px; left: 1450px;}"
                "#CC15Input   { position: absolute; top: 659.5px; left: 1450px;}"

                "#DD0Input    { position: absolute; top: 383.0px; left: 360px; }"
                "#DD1Input    { position: absolute; top: 401.5px; left: 360px; }"
                "#DD2Input    { position: absolute; top: 420.0px; left: 360px; }"
                "#DD3Input    { position: absolute; top: 438.5px; left: 360px; }"
                "#DD4Input    { position: absolute; top: 457.0px; left: 360px; }"
                "#DD5Input    { position: absolute; top: 475.5px; left: 360px; }"
                "#DD6Input    { position: absolute; top: 494.0px; left: 360px; }"
                "#DD7Input    { position: absolute; top: 512.5px; left: 360px; }"
                "#DD8Input    { position: absolute; top: 531.0px; left: 360px; }"
                "#DD9Input    { position: absolute; top: 549.5px; left: 360px; }"
                "#DD10Input   { position: absolute; top: 568.0px; left: 360px; }"
                "#DD11Input   { position: absolute; top: 586.5px; left: 360px; }"
                "#DD12Input   { position: absolute; top: 605.0px; left: 360px; }"
                "#DD13Input   { position: absolute; top: 623.5px; left: 360px; }"
                "#DD14Input   { position: absolute; top: 641.0px; left: 360px; }"
                "#DD15Input   { position: absolute; top: 659.5px; left: 360px; }"

                "#EE0Input    { position: absolute; top:  70.0px; left :1000px; }"
                
                "#sendInvButton    { position: absolute; top: 710px; left: 840px;  background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#sendPosButton    { position: absolute; top: 710px; left: 920px;  background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#sendSpeButton    { position: absolute; top: 710px; left: 1430px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#sendTX_Button    { position: absolute; top: 710px; left: 360px;  background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#set_AP_Button    { position: absolute; top:  70px; left: 1030px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "#send_D_Button    { position: absolute; top: 110px; left: 1030px; background-color: gray; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer;}"
                "</style>"
                "<script>"
                "function updateStatusPanel() {"
                " fetch('/status')"
                "   .then(response => response.text())"
                "   .then(data => {"
                "   let panel = document.getElementById('statusPanel');"
                "   panel.textContent = data;"
                "   panel.scrollTop = panel.scrollHeight;"
                " });"
                "}"
                "function toggleButton(button) {"
                "  fetch('/' + button)"
                "    .then(response => response.text())"
                "    .then(() => { location.reload(); });"
                "}"
                "function blinkButtonSuccess(button) {"
                "  let count = 0;"
                "  const maxBlinks = 5;"
                "  button.style.backgroundColor = 'green';"
                "  const blinkInterval = setInterval(() => {"
                "    if (count % 2 === 0) {"
                "      button.style.backgroundColor = 'green';"
                "    } else {"
                "      button.style.backgroundColor = 'gray';"
                "    }"
                "    count++;"
                "    if (count > maxBlinks) {"
                "      clearInterval(blinkInterval);"
                "      button.style.backgroundColor = 'gray';"
                "    }"
                "  }, 300);"
                "}"

                "function blinkButtonError(button) {"
                "  button.style.backgroundColor = 'red';"
                "  setTimeout(() => {"
                "    button.style.backgroundColor = 'gray';"
                "  }, 2000);"
                "}"

                "function sendChannel() {"
                "  const number = document.getElementById('channelInput').value;"
                "  const button = document.getElementById('sendChannelButton');"
                "  fetch('/channel?value=' + number)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Fetch error:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendDump() {"
                "  const dumpValues = [];"
                "  const button = document.getElementById('sendDumpButton');"
                "  for (let i = 0; i < 16; i++) {"
                "    const inputId = `dump${i}Input`;"
                "    const inputValue = document.getElementById(inputId).value;"
                "    const intValue = parseInt(inputValue, 10);"
                "    if (isNaN(intValue)) {"
                "      console.error(`Invalid value in input ${inputId}: ${inputValue}`);"
                "      return;"
                "    }"
                "    dumpValues.push(intValue);"
                "  }"
                "  fetch('/dump?values=' + JSON.stringify(dumpValues))"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending dump values:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendResp() {"
                "  const respValues = [];"
                "  const button = document.getElementById('sendRespButton');"
                "  for (let i = 0; i < 16; i++) {"
                "    const inputId = `resp${i}Input`;"
                "    const inputValue = document.getElementById(inputId).value;"
                "    const intValue = parseInt(inputValue, 10);"
                "    if (isNaN(intValue)) {"
                "      console.error(`Invalid value in input ${inputId}: ${inputValue}`);"
                "      return;"
                "    }"
                "    respValues.push(intValue);"
                "  }"
                "  fetch('/resp?values=' + JSON.stringify(respValues))"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending resp values:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendCheckboxState() {"
                "  let value = 0;"
                "  const button = document.getElementById('sendInvButton');"
                "  for (let i = 0; i < 16; i++) {"
                "    let checkbox = document.getElementById('CB' + i + 'Input');"
                "    if (checkbox.checked) { value |= (1 << i); }"
                "  }"
                "  fetch('/send?value=' + value)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending checkbox state:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendCheckbox1State() {"
                "  let value = 0;"
                "  const button = document.getElementById('sendPosButton');"
                "  for (let i = 0; i < 16; i++) {"
                "    let checkbox = document.getElementById('CA' + i + 'Input');"
                "    if (checkbox.checked) { value |= (1 << i); }"
                "  }"
                "  fetch('/send1?value=' + value)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending checkbox1 state:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendCheckbox2State() {"
                "  let value = 0;"
                "  const button = document.getElementById('sendSpeButton');"
                "  for (let i = 0; i < 16; i++) {"
                "    let checkbox = document.getElementById('CC' + i + 'Input');"
                "    if (checkbox.checked) { value |= (1 << i); }"
                "  }"
                "  fetch('/send2?value=' + value)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending checkbox2 state:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendCheckbox3State() {"
                "  let value = 0;"
                "  const button = document.getElementById('sendTX_Button');"
                "  for (let i = 0; i < 16; i++) {"
                "    let select = document.getElementById('DD' + i + 'Input');"
                "    let val = parseInt(select.value) & 0x03;"
                "    value |= (val << (i * 2));"
                "  }"
                "  value >>>= 0;"
                "  fetch('/send3?value=' + value)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending checkbox3 state:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "function sendDumptoMaster() {"
                "fetch('/sendToMaster');}"

                "function sendCheckbox4State() {"
                "  let value = 0;"
                "  const button = document.getElementById('set_AP_Button');"
                "  let checkbox = document.getElementById('EE0Input');"
                "  if (checkbox.checked) { value = 1; }"
                "  fetch('/send4?value=' + value)"
                "    .then(response => {"
                "      if (response.ok) {"
                "        blinkButtonSuccess(button);"
                "      } else {"
                "        blinkButtonError(button);"
                "      }"
                "    })"
                "    .catch(error => {"
                "      console.error('Error sending checkbox4 state:', error);"
                "      blinkButtonError(button);"
                "    });"
                "}"

                "</script>"
                "</head>"
                "<body>"
                "<h1>" + String(deviceName) + "</h1>"
                "<div id='table1' class='table-box' style='top: 270px; left: 50px; width: 250px;'>"
                //"<div class='box'>"
                "<h2>Data from TX16</h2>"
                "<table>"
                "<thead><tr><th>Channel</th><th>Value</th></tr></thead>"
                "<tbody>"
                "<tr><td>1</td><td class='dynamic'>" + String(serial_data[0]) + "</td></tr>"
                "<tr><td>2</td><td class='dynamic'>" + String(serial_data[1]) + "</td></tr>"
                "<tr><td>3</td><td class='dynamic'>" + String(serial_data[2]) + "</td></tr>"
                "<tr><td>4</td><td class='dynamic'>" + String(serial_data[3]) + "</td></tr>"
                "<tr><td>5</td><td class='dynamic'>" + String(serial_data[4]) + "</td></tr>"
                "<tr><td>6</td><td class='dynamic'>" + String(serial_data[5]) + "</td></tr>"
                "<tr><td>7</td><td class='dynamic'>" + String(serial_data[6]) + "</td></tr>"
                "<tr><td>8</td><td class='dynamic'>" + String(serial_data[7]) + "</td></tr>"
                "<tr><td>9</td><td class='dynamic'>" + String(serial_data[8]) + "</td></tr>"
                "<tr><td>10</td><td class='dynamic'>" + String(serial_data[9]) + "</td></tr>"
                "<tr><td>11</td><td class='dynamic'>" + String(serial_data[10]) + "</td></tr>"
                "<tr><td>12</td><td class='dynamic'>" + String(serial_data[11]) + "</td></tr>"
                "<tr><td>13</td><td class='dynamic'>" + String(serial_data[12]) + "</td></tr>"
                "<tr><td>14</td><td class='dynamic'>" + String(serial_data[13]) + "</td></tr>"
                "<tr><td>15</td><td class='dynamic'>" + String(serial_data[14]) + "</td></tr>"
                "<tr><td>16</td><td class='dynamic'>" + String(serial_data[15]) + "</td></tr>"
                "</tbody>"
                "</table>"
                "</div>"

                "<div id='table2' class='table-box' style='top: 270px; left: 450px; width: 250px;'>"
                "<h2>Data from DJI</h2>"
                "<table>"
                "<thead><tr><th>Channel</th><th>Value</th></tr></thead>"
                "<tbody>"
                "<tr><td>1</td><td class='dynamic'>" + String(sbus_0_data[0]) + "</td></tr>"
                "<tr><td>2</td><td class='dynamic'>" + String(sbus_0_data[1]) + "</td></tr>"
                "<tr><td>3</td><td class='dynamic'>" + String(sbus_0_data[2]) + "</td></tr>"
                "<tr><td>4</td><td class='dynamic'>" + String(sbus_0_data[3]) + "</td></tr>"
                "<tr><td>5</td><td class='dynamic'>" + String(sbus_0_data[4]) + "</td></tr>"
                "<tr><td>6</td><td class='dynamic'>" + String(sbus_0_data[5]) + "</td></tr>"
                "<tr><td>7</td><td class='dynamic'>" + String(sbus_0_data[6]) + "</td></tr>"
                "<tr><td>8</td><td class='dynamic'>" + String(sbus_0_data[7]) + "</td></tr>"
                "<tr><td>9</td><td class='dynamic'>" + String(sbus_0_data[8]) + "</td></tr>"
                "<tr><td>10</td><td class='dynamic'>" + String(sbus_0_data[9]) + "</td></tr>"
                "<tr><td>11</td><td class='dynamic'>" + String(sbus_0_data[10]) + "</td></tr>"
                "<tr><td>12</td><td class='dynamic'>" + String(sbus_0_data[11]) + "</td></tr>"
                "<tr><td>13</td><td class='dynamic'>" + String(sbus_0_data[12]) + "</td></tr>"
                "<tr><td>14</td><td class='dynamic'>" + String(sbus_0_data[13]) + "</td></tr>"
                "<tr><td>15</td><td class='dynamic'>" + String(sbus_0_data[14]) + "</td></tr>"
                "<tr><td>16</td><td class='dynamic'>" + String(sbus_0_data[15]) + "</td></tr>"
                "</tbody>"
                "</table>"
                "</div>"

                "<div id='table3' class='table-box' style='top: 270px; left: 1000px; width: 250px;'>"
                "<h2>Data to FC</h2>"
                "<table>"
                "<thead><tr><th>Channel</th><th>Value</th></tr></thead>"
                "<tbody>"
                "<tr><td>1</td><td class='dynamic'>" + String(sent_data[0]) + "</td></tr>"
                "<tr><td>2</td><td class='dynamic'>" + String(sent_data[1]) + "</td></tr>"
                "<tr><td>3</td><td class='dynamic'>" + String(sent_data[2]) + "</td></tr>"
                "<tr><td>4</td><td class='dynamic'>" + String(sent_data[3]) + "</td></tr>"
                "<tr><td>5</td><td class='dynamic'>" + String(sent_data[4]) + "</td></tr>"
                "<tr><td>6</td><td class='dynamic'>" + String(sent_data[5]) + "</td></tr>"
                "<tr><td>7</td><td class='dynamic'>" + String(sent_data[6]) + "</td></tr>"
                "<tr><td>8</td><td class='dynamic'>" + String(sent_data[7]) + "</td></tr>"
                "<tr><td>9</td><td class='dynamic'>" + String(sent_data[8]) + "</td></tr>"
                "<tr><td>10</td><td class='dynamic'>" + String(sent_data[9]) + "</td></tr>"
                "<tr><td>11</td><td class='dynamic'>" + String(sent_data[10]) + "</td></tr>"
                "<tr><td>12</td><td class='dynamic'>" + String(sent_data[11]) + "</td></tr>"
                "<tr><td>13</td><td class='dynamic'>" + String(sent_data[12]) + "</td></tr>"
                "<tr><td>14</td><td class='dynamic'>" + String(sent_data[13]) + "</td></tr>"
                "<tr><td>15</td><td class='dynamic'>" + String(sent_data[14]) + "</td></tr>"
                "<tr><td>16</td><td class='dynamic'>" + String(sent_data[15]) + "</td></tr>"
                "</tbody>"
                "</table>"
                "</div>"

                "<div id='statusPanel' style='width: 300px; position: absolute; top: 50px; left: 1200px; height: 120px; border: 1px solid #ccc; padding: 10px; overflow-y: auto; background: #f0f0f0; white-space: pre; font-family: monospace;'></div>"

                "<input id='channelInput' type='number' placeholder='Enter a number' value='" + String(new_channel + 1) + "'>"
                "<button id='sendChannelButton' class='button' onclick='sendChannel()'>Send Channel</button>"
                "<p id='textLine1'>DATA FROM TX16S</p>"
                "<p id='textLine2'>Set channel to switch between controllers</p>"
                "<p id='textLine4'>DATA FROM DJI</p>"
                "<p id='textLine6'>Dump data</p>"
                "<p id='textLine7'>Set conformities</p> "
                "<p id='textLine8'>Special</p>"
                "<input id='dump0Input' type='number' placeholder='' value='" + String(dump_data[0]) + "'>"
                "<input id='dump1Input' type='number' placeholder='' value='" + String(dump_data[1]) + "'>"
                "<input id='dump2Input' type='number' placeholder='' value='" + String(dump_data[2]) + "'>"
                "<input id='dump3Input' type='number' placeholder='' value='" + String(dump_data[3]) + "'>"
                "<input id='dump4Input' type='number' placeholder='' value='" + String(dump_data[4]) + "'>"
                "<input id='dump5Input' type='number' placeholder='' value='" + String(dump_data[5]) + "'>"
                "<input id='dump6Input' type='number' placeholder='' value='" + String(dump_data[6]) + "'>"
                "<input id='dump7Input' type='number' placeholder='' value='" + String(dump_data[7]) + "'>"
                "<input id='dump8Input' type='number' placeholder='' value='" + String(dump_data[8]) + "'>"
                "<input id='dump9Input' type='number' placeholder='' value='" + String(dump_data[9]) + "'>"
                "<input id='dump10Input' type='number' placeholder='' value='" + String(dump_data[10]) + "'>"
                "<input id='dump11Input' type='number' placeholder='' value='" + String(dump_data[11]) + "'>"
                "<input id='dump12Input' type='number' placeholder='' value='" + String(dump_data[12]) + "'>"
                "<input id='dump13Input' type='number' placeholder='' value='" + String(dump_data[13]) + "'>"
                "<input id='dump14Input' type='number' placeholder='' value='" + String(dump_data[14]) + "'>"
                "<input id='dump15Input' type='number' placeholder='' value='" + String(dump_data[15]) + "'>"
                "<button id='sendDumpButton'    class='button' onclick='sendDump()'>Set Dump</button>"

                "<input id='resp0Input' type='number' placeholder='' value='" + String(resp_data[0]) + "'>"
                "<input id='resp1Input' type='number' placeholder='' value='" + String(resp_data[1]) + "'>"
                "<input id='resp2Input' type='number' placeholder='' value='" + String(resp_data[2]) + "'>"
                "<input id='resp3Input' type='number' placeholder='' value='" + String(resp_data[3]) + "'>"
                "<input id='resp4Input' type='number' placeholder='' value='" + String(resp_data[4]) + "'>"
                "<input id='resp5Input' type='number' placeholder='' value='" + String(resp_data[5]) + "'>"
                "<input id='resp6Input' type='number' placeholder='' value='" + String(resp_data[6]) + "'>"
                "<input id='resp7Input' type='number' placeholder='' value='" + String(resp_data[7]) + "'>"
                "<input id='resp8Input' type='number' placeholder='' value='" + String(resp_data[8]) + "'>"
                "<input id='resp9Input' type='number' placeholder='' value='" + String(resp_data[9]) + "'>"
                "<input id='resp10Input' type='number' placeholder='' value='" + String(resp_data[10]) + "'>"
                "<input id='resp11Input' type='number' placeholder='' value='" + String(resp_data[11]) + "'>"
                "<input id='resp12Input' type='number' placeholder='' value='" + String(resp_data[12]) + "'>"
                "<input id='resp13Input' type='number' placeholder='' value='" + String(resp_data[13]) + "'>"
                "<input id='resp14Input' type='number' placeholder='' value='" + String(resp_data[14]) + "'>"
                "<input id='resp15Input' type='number' placeholder='' value='" + String(resp_data[15]) + "'>"
                "<button id='sendRespButton'    class='button' onclick='sendResp()'>Set Conf</button>"

                "<input id='CB0Input' type='checkbox'" + String((inv_flags & 1) ? " checked" : "") + ">"
                "<input id='CB1Input' type='checkbox'" + String((inv_flags & 2) ? " checked" : "") + ">"
                "<input id='CB2Input' type='checkbox'" + String((inv_flags & 4) ? " checked" : "") + ">"
                "<input id='CB3Input' type='checkbox'" + String((inv_flags & 8) ? " checked" : "") + ">"
                "<input id='CB4Input' type='checkbox'" + String((inv_flags & 16) ? " checked" : "") + ">"
                "<input id='CB5Input' type='checkbox'" + String((inv_flags & 32) ? " checked" : "") + ">"
                "<input id='CB6Input' type='checkbox'" + String((inv_flags & 64) ? " checked" : "") + ">"
                "<input id='CB7Input' type='checkbox'" + String((inv_flags & 128) ? " checked" : "") + ">"
                "<input id='CB8Input' type='checkbox'" + String((inv_flags & 256) ? " checked" : "") + ">"
                "<input id='CB9Input' type='checkbox'" + String((inv_flags & 512) ? " checked" : "") + ">"
                "<input id='CB10Input' type='checkbox'" + String((inv_flags & 1024) ? " checked" : "") + ">"
                "<input id='CB11Input' type='checkbox'" + String((inv_flags & 2048) ? " checked" : "") + ">"
                "<input id='CB12Input' type='checkbox'" + String((inv_flags & 4096) ? " checked" : "") + ">"
                "<input id='CB13Input' type='checkbox'" + String((inv_flags & 8192) ? " checked" : "") + ">"
                "<input id='CB14Input' type='checkbox'" + String((inv_flags & 16384) ? " checked" : "") + ">"
                "<input id='CB15Input' type='checkbox'" + String((inv_flags & 32768) ? " checked" : "") + ">"

                "<input id='CA0Input' type='checkbox'" + String((conf_flags & 1) ? " checked" : "") + ">"
                "<input id='CA1Input' type='checkbox'" + String((conf_flags & 2) ? " checked" : "") + ">"
                "<input id='CA2Input' type='checkbox'" + String((conf_flags & 4) ? " checked" : "") + ">"
                "<input id='CA3Input' type='checkbox'" + String((conf_flags & 8) ? " checked" : "") + ">"
                "<input id='CA4Input' type='checkbox'" + String((conf_flags & 16) ? " checked" : "") + ">"
                "<input id='CA5Input' type='checkbox'" + String((conf_flags & 32) ? " checked" : "") + ">"
                "<input id='CA6Input' type='checkbox'" + String((conf_flags & 64) ? " checked" : "") + ">"
                "<input id='CA7Input' type='checkbox'" + String((conf_flags & 128) ? " checked" : "") + ">"
                "<input id='CA8Input' type='checkbox'" + String((conf_flags & 256) ? " checked" : "") + ">"
                "<input id='CA9Input' type='checkbox'" + String((conf_flags & 512) ? " checked" : "") + ">"
                "<input id='CA10Input' type='checkbox'" + String((conf_flags & 1024) ? " checked" : "") + ">"
                "<input id='CA11Input' type='checkbox'" + String((conf_flags & 2048) ? " checked" : "") + ">"
                "<input id='CA12Input' type='checkbox'" + String((conf_flags & 4096) ? " checked" : "") + ">"
                "<input id='CA13Input' type='checkbox'" + String((conf_flags & 8192) ? " checked" : "") + ">"
                "<input id='CA14Input' type='checkbox'" + String((conf_flags & 16384) ? " checked" : "") + ">"
                "<input id='CA15Input' type='checkbox'" + String((conf_flags & 32768) ? " checked" : "") + ">"

                "<input id='CC0Input' type='checkbox'" + String((sp_channels & 1) ? " checked" : "") + ">"
                "<input id='CC1Input' type='checkbox'" + String((sp_channels & 2) ? " checked" : "") + ">"
                "<input id='CC2Input' type='checkbox'" + String((sp_channels & 4) ? " checked" : "") + ">"
                "<input id='CC3Input' type='checkbox'" + String((sp_channels & 8) ? " checked" : "") + ">"
                "<input id='CC4Input' type='checkbox'" + String((sp_channels & 16) ? " checked" : "") + ">"
                "<input id='CC5Input' type='checkbox'" + String((sp_channels & 32) ? " checked" : "") + ">"
                "<input id='CC6Input' type='checkbox'" + String((sp_channels & 64) ? " checked" : "") + ">"
                "<input id='CC7Input' type='checkbox'" + String((sp_channels & 128) ? " checked" : "") + ">"
                "<input id='CC8Input' type='checkbox'" + String((sp_channels & 256) ? " checked" : "") + ">"
                "<input id='CC9Input' type='checkbox'" + String((sp_channels & 512) ? " checked" : "") + ">"
                "<input id='CC10Input' type='checkbox'" + String((sp_channels & 1024) ? " checked" : "") + ">"
                "<input id='CC11Input' type='checkbox'" + String((sp_channels & 2048) ? " checked" : "") + ">"
                "<input id='CC12Input' type='checkbox'" + String((sp_channels & 4096) ? " checked" : "") + ">"
                "<input id='CC13Input' type='checkbox'" + String((sp_channels & 8192) ? " checked" : "") + ">"
                "<input id='CC14Input' type='checkbox'" + String((sp_channels & 16384) ? " checked" : "") + ">"
                "<input id='CC15Input' type='checkbox'" + String((sp_channels & 32768) ? " checked" : "") + ">"

                "<select id='DD0Input'>"
                "  <option value='0'" + String(((TX_setings >> 0) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 0) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 0) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD1Input'>"
                "  <option value='0'" + String(((TX_setings >> 2) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 2) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 2) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD2Input'>"
                "  <option value='0'" + String(((TX_setings >> 4) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 4) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 4) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD3Input'>"
                "  <option value='0'" + String(((TX_setings >> 6) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 6) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 6) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD4Input'>"
                "  <option value='0'" + String(((TX_setings >> 8) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 8) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 8) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD5Input'>"
                "  <option value='0'" + String(((TX_setings >> 10) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 10) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 10) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD6Input'>"
                "  <option value='0'" + String(((TX_setings >> 12) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 12) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 12) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD7Input'>"
                "  <option value='0'" + String(((TX_setings >> 14) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 14) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 14) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD8Input'>"
                "  <option value='0'" + String(((TX_setings >> 16) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 16) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 16) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD9Input'>"
                "  <option value='0'" + String(((TX_setings >> 18) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 18) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 18) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD10Input'>"
                "  <option value='0'" + String(((TX_setings >> 20) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 20) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 20) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD11Input'>"
                "  <option value='0'" + String(((TX_setings >> 22) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 22) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 22) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD12Input'>"
                "  <option value='0'" + String(((TX_setings >> 24) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 24) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 24) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD13Input'>"
                "  <option value='0'" + String(((TX_setings >> 26) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 26) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 26) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD14Input'>"
                "  <option value='0'" + String(((TX_setings >> 28) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 28) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 28) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"
                "<select id='DD15Input'>"
                "  <option value='0'" + String(((TX_setings >> 30) & 0x03) == 0 ? " selected" : "") + ">Many</option>"
                "  <option value='1'" + String(((TX_setings >> 30) & 0x03) == 1 ? " selected" : "") + ">Three</option>"
                "  <option value='2'" + String(((TX_setings >> 30) & 0x03) == 2 ? " selected" : "") + ">Two</option>"
                "</select>"

                "<input id='EE0Input' type='checkbox'" + String(AP_setings ? " checked" : "") + ">"

                "<button id='sendInvButton'    class='button' onclick='sendCheckboxState()'>Set Inv</button>"
                "<button id='sendPosButton'    class='button' onclick='sendCheckbox1State()'>Set Pos</button>"
                "<button id='sendSpeButton'    class='button' onclick='sendCheckbox2State()'>Set Special</button>"
                "<button id='sendTX_Button'    class='button' onclick='sendCheckbox3State()'>Set Setings</button>"
                "<button id='set_AP_Button'    class='button' onclick='sendCheckbox4State()'>AP  Setings</button>"
                "<button id='send_D_Button'    class='button' onclick='sendDumptoMaster()'>Set as Dump</button>"
                "<script>"
                "function updateTable(id, endpoint) {"
                " fetch(endpoint)"
                "   .then(response => response.json())"
                "   .then(data => {"
                "     const tableRows = document.querySelectorAll(`#${id} .dynamic`);"
                "     data.forEach((value, index) => {"
                "       tableRows[index].innerText = value;"
                "     });"
                "    })"
                "   .catch(error => console.error('Error updating table:', error));"
                " }"
                "setInterval(() => updateTable('table1', '/table1-data'), 1000);"
                "setInterval(() => updateTable('table2', '/table2-data'), 1000);"
                "setInterval(() => updateTable('table3', '/table3-data'), 1000);"
                "setInterval(updateStatusPanel, 2000);"
                "updateStatusPanel();"
                "</script>"
                "</body>"
                "</html>";
  server.send(200, "text/html", html);
}

void handleTable1Update() {
  String json = "[";
  for (int i = 0; i < 16; i++) {
    json += String(serial_data[i]);
    if (i < 15) json += ",";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleTable2Update() {
  String json = "[";
  for (int i = 0; i < 16; i++) {
    json += String(sbus_0_data[i]);
    if (i < 15) json += ",";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleTable3Update() {
  String json = "[";
  for (int i = 0; i < 16; i++) {
    json += String(sent_data[i]);
    if (i < 15) json += ",";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleChannel() {
  if (server.hasArg("value")) {
    String number = server.arg("value");
    ESP_Combiner.set_TX12_switcher_channel((uint8_t)number.toInt() - 1);
    new_channel = ESP_Combiner.get_TX12_switcher_channel();
    EEPROM.put(0, new_channel);
    EEPROM.commit();
    ESP_Combiner.write_to_Log("New Channel: " + String(new_channel + 1));
    server.send(200, "text/plain", "Received channel: " + number);    
  } else {
    server.send(400, "text/plain", "No channel provided.");
  }
}

void handleDumpUpdate() {
  if (!server.hasArg("values")) {
    server.send(400, "text/plain", "Bad Request: Missing 'values' parameter");
    return;
  }
  String jsonString  = server.arg("values");
  int16_t dumpArray[16];
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, jsonString );
  if (error) {
    server.send(400, "text/plain", "Bad Request: Invalid JSON format");
    return;
  }
  if (!doc.is<JsonArray>() || doc.size() != 16) {
    server.send(400, "text/plain", "Bad Request: 'values' must be an array of 16 integers");
    return;
  }
  JsonArray jsonArray = doc.as<JsonArray>();
  for (size_t i = 0; i < 16; i++) {
    if (!jsonArray[i].is<int>()) {
      server.send(400, "text/plain", "Bad Request: All elements must be integers");
      return;
    }
    dumpArray[i] = static_cast<int16_t>(jsonArray[i].as<int>());
  }
  String message = "New dump setted: ";
  for (int i = 0; i < 16; i++) {    
    ESP_Combiner.set_dump_data(i, dumpArray[i]);
    EEPROM.put(1 + 2 * i, dumpArray[i]);
    if(!EEPROM.commit()) {message += " ERROR ";}
    message += String(dumpArray[i]);
    message += i == 15 ? ";" : ", "; 
  }
  ESP_Combiner.write_to_Log(message);
  server.send(200, "text/plain", "Dump updated successfully");
}

void handleRespUpdate() {
  if (!server.hasArg("values")) {
    server.send(400, "text/plain", "Bad Request: Missing 'values' parameter");
    return;
  }
  String jsonString  = server.arg("values");
  int16_t respArray[16];
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, jsonString );
  if (error) {
    server.send(400, "text/plain", "Bad Request: Invalid JSON format");
    return;
  }
  if (!doc.is<JsonArray>() || doc.size() != 16) {
    server.send(400, "text/plain", "Bad Request: 'values' must be an array of 16 integers");
    return;
  }
  JsonArray jsonArray = doc.as<JsonArray>();
  for (size_t i = 0; i < 16; i++) {
    if (!jsonArray[i].is<int>()) {
      server.send(400, "text/plain", "Bad Request: All elements must be integers");
      return;
    }
    respArray[i] = static_cast<int16_t>(jsonArray[i].as<int>());
  }
  String message = "New confirmities setted: ";
  for (int i = 0; i < 16; i++) {    
    ESP_Combiner.set_resp_data(i, respArray[i]);
    EEPROM.put(33 + i, respArray[i]);
    if(!EEPROM.commit()) {message += " ERROR ";}
    message += String(respArray[i]);
    message += i == 15 ? ";" : ", ";
  }
  ESP_Combiner.write_to_Log(message);
  server.send(200, "text/plain", "Resp updated successfully");
}

void handleInvUpdate() {
  if (server.hasArg("value")) {
    inv_flags = server.arg("value").toInt();
    ESP_Combiner.set_inversion_flags(inv_flags);
    EEPROM.put(49, inv_flags);
    if(!EEPROM.commit()) {ESP_Combiner.write_to_Log("ERROR");}
    server.send(200, "text/plain", "Received: " + server.arg("value"));
    ESP_Combiner.write_to_Log("New inversion flags: " + String(inv_flags));
  } else {
    server.send(400, "text/plain", "No data received.");
  }
}

void handlePosUpdate() {
  if (server.hasArg("value")) {
    conf_flags = server.arg("value").toInt();
    ESP_Combiner.set_pos_conf(conf_flags);
    EEPROM.put(51, conf_flags);
    if(!EEPROM.commit()) {ESP_Combiner.write_to_Log("ERROR");}
    server.send(200, "text/plain", "Received: " + server.arg("value"));
    ESP_Combiner.write_to_Log("New position config : " + String(conf_flags));
  } else {
    server.send(400, "text/plain", "No data received.");
  }
}

void handleSpaUpdate() {
  if (server.hasArg("value")) {
    sp_channels = server.arg("value").toInt();
    ESP_Combiner.set_spetial_channels(sp_channels);
    EEPROM.put(53, sp_channels);
    if(!EEPROM.commit()) {ESP_Combiner.write_to_Log("ERROR");}
    server.send(200, "text/plain", "Received: " + server.arg("value"));
    ESP_Combiner.write_to_Log("New special channels : " + String(sp_channels));
  } else {
    server.send(400, "text/plain", "No data received.");
  }
}

void handleTX_Update() {
  if (server.hasArg("value")) {
    TX_setings = server.arg("value").toInt();
    ESP_Combiner.set_TX_setings(TX_setings);
    EEPROM.put(55, TX_setings);
    if(!EEPROM.commit()) {ESP_Combiner.write_to_Log("ERROR");}
    server.send(200, "text/plain", "Received: " + server.arg("value"));
    ESP_Combiner.write_to_Log("New TX_settings : " + String(TX_setings));
  } else {
    server.send(400, "text/plain", "No data received.");
  }
}

void handleAP_Update() {
  if (server.hasArg("value")) {
    AP_setings = server.arg("value").toInt();
    ESP_Combiner.set_AP_setings(AP_setings);
    EEPROM.put(59, AP_setings);
    if(!EEPROM.commit()) {ESP_Combiner.write_to_Log("ERROR");}
    server.send(200, "text/plain", "Received: " + server.arg("value"));
    ESP_Combiner.write_to_Log("New AP setting : " + String(AP_setings ? "On" : "Off"));
  } else {
    server.send(400, "text/plain", "No data received.");
  }
}

void SendSetings() {
  //EEPROM.begin(EEPROM_SIZE);
  char dumpBuffer[DUMP_SIZE + 6];
  strcpy(dumpBuffer, "DUMP:");
  for (int j = 0; j < DUMP_SIZE; j++) {
    dumpBuffer[5 + j] = EEPROM.read(j);
  }
  dumpBuffer[5 + DUMP_SIZE] = '\0';
  //EEPROM.end();
  udp.beginPacket(ipMaster, UDP_PORT);
  udp.write((uint8_t*)dumpBuffer, 5 + DUMP_SIZE);
  udp.endPacket();
  server.send(200, "text/plain", "Dump sent");
}

void handleStatus() {
  String message = ESP_Combiner.get_Log();
  if (message.length() > 1024) {
    message = message.substring(message.length() - 1024);
  }
  server.send(200, "text/plain", message);
}

void setup() {  
/*#ifdef DEBUG
  Serial.begin(115200);
  while (!Serial) {}
#endif*/
  ESP_Combiner.begin();
  pinMode(4, INPUT_PULLUP);
  AP_setings     = ESP_Combiner.get_AP_setings();
  startAP();
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else { // U_SPIFFS
      type = "filesystem";
    }
  });
  ArduinoOTA.onEnd([]() {});
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {});
  ArduinoOTA.onError([](ota_error_t error) {});
  ArduinoOTA.begin();
#ifdef  WEBSERVER
  serial_data = ESP_Combiner.get_array_serial();
  sbus_0_data = ESP_Combiner.get_array_sbus_0();
  sent_data   = ESP_Combiner.get_sent_data();
  new_channel    = ESP_Combiner.get_TX12_switcher_channel();
  inv_flags      = ESP_Combiner.get_inversion_flags();
  conf_flags     = ESP_Combiner.get_pos_conf();
  sp_channels    = ESP_Combiner.get_spetial_channels();
  TX_setings     = ESP_Combiner.get_TX_setings();

  //startAP();/**/
  server.on("/", handleRoot);
  server.on("/channel", handleChannel);
  server.on("/table1-data", handleTable1Update);
  server.on("/table2-data", handleTable2Update);
  server.on("/table3-data", handleTable3Update);
  server.on("/dump", handleDumpUpdate);
  server.on("/resp", handleRespUpdate);
  server.on("/send", handleInvUpdate);
  server.on("/send1", handlePosUpdate);
  server.on("/send2", handleSpaUpdate);
  server.on("/send3", handleTX_Update);
  server.on("/send4", handleAP_Update);
  server.on("/status", handleStatus);
  server.on("/sendToMaster", SendSetings);
  server.begin();
#endif
  ESP_Combiner.initiation_EEPROM();     //   HAVE TO BE REMOVED !!!!!!!
  int switchState = digitalRead(4);
  if (switchState == LOW) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    WiFi_turned_on = false;
  }
}

void loop() {
#ifdef WEBSERVER
  server.handleClient();
#endif
  ESP_Combiner.send_data();
  turn_on_WiFi();  
  ArduinoOTA.handle();
  if (WiFi_turned_on && AP_Connected) {
    int packetSize = udp.parsePacket();
    if (packetSize) {
      char packetBuffer[80];
      int len = udp.read(packetBuffer, 80);
      if (len < 0) return;
      if (len > 79) len = 79;
      packetBuffer[len] = '\0';

      if (strncmp(packetBuffer, "NEWNAME:", 8) == 0) {
        String newName = String(packetBuffer + 8);

        newName.toCharArray(deviceName, 16);
        saveNameToEEPROM(deviceName);

        delay(1000);
        ESP.restart();
      }
      else if (strncmp(packetBuffer, "DUMP:", 5) == 0) {
        saveDumpToEEPROM((uint8_t*)(packetBuffer + 5), len - 5);
        delay(1000);
        ESP.restart();
      }

      else if (strncmp(packetBuffer, "AP:", 3) == 0) {

        String data = String(packetBuffer + 3);
        int p1 = data.indexOf('|');
        int p2 = data.indexOf('|', p1 + 1);

        if (p1 < 0 || p2 < 0) {
          Serial.println("AP packet format error");
          return;
        }

        String ssid  = data.substring(0, p1);
        String pass  = data.substring(p1 + 1, p2);
        String ipStr = data.substring(p2 + 1);

        Serial.println("Received AP redirect:");
        Serial.println("SSID: " + ssid);
        Serial.println("PASS: " + pass);
        Serial.println("MASTER IP: " + ipStr);
        ipMaster.fromString(ipStr);

        //saveAP_SSID_to_EEPROM(ssid.c_str());
        //saveAP_PASS_to_EEPROM(pass.c_str());
        //saveMasterIP_to_EEPROM(ipStr.c_str());
        if (Choose_WIFI((char*)ssid.c_str(), (char*)pass.c_str())) {
          Serial.println("AP has been changed");
        }
        else {
          Serial.println("Error while changing AP");
          ipMaster.fromString("192.168.4.1");
          Choose_WIFI("ESP_MASTER_AP", ""); 
        }
        delay(500);
      }
    }
    unsigned long currentMillis = millis();
    if (currentMillis - lastSendTime > sendInterval) {
      lastSendTime = currentMillis;
      sendNameToMaster(ipMaster);
    }
  }
}

void turn_on_WiFi() {
  if (Turn_off_WIFI_completely) {return;}
  if (WiFi.getMode() == WIFI_AP) {
    if (WiFi.softAPgetStationNum()) {last_time_had_client = millis();}
    if ((millis() - last_time_had_client) > 60000) {Turn_off_WIFI_completely = true; WiFi.disconnect(true); WiFi.mode(WIFI_OFF); WiFi_turned_on = false; }
  }
  if (millis() - last_time_checked_switcher > 1000) {
    int switchState = digitalRead(4);
    
    if (switchState == LOW) {
      if ((WiFi.status() == WL_CONNECTED) || (WiFi.getMode() == WIFI_MODE_AP)) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
      }
      WiFi_turned_on = false;
    } else {
      if ((WiFi.status() != WL_CONNECTED) && (WiFi.getMode() != WIFI_MODE_AP)) { 
        startAP();  
      }
      WiFi_turned_on = true;
    }
    last_time_checked_switcher = millis();
  }
}


bool Choose_WIFI(char* ssid, char* password) {
  udp.stop();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  loadNameFromEEPROM();

  WiFi.begin(ssid, password);
  for (int i = 0; i < 10; i++) {
    if (WiFi.status() == WL_CONNECTED) {
      udp.begin(UDP_PORT);
      sendNameToMaster(ipMaster);
      AP_Connected = true;
      return true;
    }
    delay(1000);
  }
  return false;
}

void startAP() {
  if (!Choose_WIFI(ssid1, password1) && AP_setings){
    char* apSSID = deviceName;
    char* apPassword = "";
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSSID, apPassword);
    AP_Connected = false;
    last_time_had_client = millis();
  }
}

void saveNameToEEPROM(const char* name) {
    
    //EEPROM.begin(EEPROM_SIZE);
    for (int i = 0; i < 16; i++) {
      EEPROM.write(DEVICE_NAME_ADDR + i, name[i]);
    }
    EEPROM.commit();
    //EEPROM.end();
}

void saveDumpToEEPROM(const uint8_t* data, int length) {
  if (length > 60) {length = 60;}

  //EEPROM.begin(EEPROM_SIZE);
  for (int i = 0; i < length; i++) {
    EEPROM.write(i, data[i]);
  }
  EEPROM.commit();
  //EEPROM.end();
}

void loadNameFromEEPROM() {
    //EEPROM.begin(EEPROM_SIZE);
    for (int i = 0; i < 16; i++) {
      deviceName[i] = EEPROM.read(DEVICE_NAME_ADDR + i);
    }
    //EEPROM.end();
    deviceName[16] = '\0';
}

void sendNameToMaster(IPAddress masterIP) {
    udp.beginPacket(masterIP, UDP_PORT);
    udp.print("NAME:" + String(deviceName));
    udp.endPacket();
}
