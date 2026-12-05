/*
  RadioLib Raspberry Pi Pico example for Waveshare Core1262-868M-hf LoRa module

  Licensed under the MIT License

  Copyright (c) 2024 fruit-bat

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
*/

#include <pico/stdlib.h>

#include "setup.h"

// create a new instance of the HAL class
PicoHal* hal = new PicoHal(
  SPI_PORT,
  SPI_RX, 
  SPI_TX, 
  SPI_SCK
);

Module* module = new Module(
  hal, 
  LORA_CS, 
  LORA_DIO1, 
  LORA_RST, 
  LORA_BUSY
);

SX1262 radio(module);

uint16_t make_radio() {

  // Just wait a bit before using the serial output, to avoid garbled text
  hal->delay(2000);

  printf("[SX1262] Initializing ... \n");

  // Configure the pins that are used for switching between RX and TX modes.
  // These pins control the RF antenna switch on the Core1262-868M-hf LoRa module.
  // It contains an RTC6603SP SPDT antenna switch
  radio.setRfSwitchPins(LORA_RXEN, LORA_TXEN);

  // setRfSwitchPins() makes RXEN and TXEN outputs but leaves them both low
  // until the first receive or transmit, and the RTC6603SP has no defined
  // state for that. Start in RX.
  module->setRfSwitchState(Module::MODE_RX);

//  radio.invertIQ(true);   // start false, then try true
//  radio.setDio1Action(IrqDio1);

  // TCXO voltage and regulator are set before begin().
  radio.tcxoVoltage = RadioLibTCXOVoltage_t::Voltage1V8;
  radio.useRegulatorLDO = false;  // DC-DC (LDO works too)

  ConfigLoRa_t config;
  config.frequency = 868200000;           // Hz
  config.bandwidth = 125000;              // Hz
  config.spreadingFactor = 8;             // 7-12 for LoRa
  config.codingRate = 5;                  // coding rate denominator, 4-8 (4 means no coding)
  config.syncWord = 0x12;                 // 0x12 for private LoRa networks, 0x34 for public LoRa networks
  config.power = RADIO_TXPOWER_DBM;       // dBm, -9 to +22
  config.preambleLength = 18;             // symbols

  int16_t state = radio.begin(config);
  if (state != RADIOLIB_ERR_NONE) {
    printf("failed begin, code %d\n", state);
    return 1;
  }

  // begin() always makes DIO2 drive an RF switch. On the Core1262 the switch
  // is RXEN/TXEN and DIO2 only goes to a module pin, so turn that off.
  state = radio.setDio2AsRfSwitch(false);
  if (state != RADIOLIB_ERR_NONE) {
    printf("failed setDio2AsRfSwitch, code %d\n", state);
    return 1;
  }

  hal->delay(10);  // after setTCXO, wait for the TCXO to stabilize before doing anything else with the radio

  printf("[SX1262] %.1f MHz, 125 kHz, SF8, CR 4/5, sync 0x12, %d dBm, preamble 18\n",
         config.frequency / 1e6, (int)config.power);
  printf("Initialise success!\n");

  return 0;
}
