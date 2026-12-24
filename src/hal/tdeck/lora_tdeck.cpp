// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(BOARD_TDECK)

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

#include "hal/board.h"
#include "hal/tdeck/pins_tdeck.h"

// The SX1262 shares the SPI bus begun in board::begin(); every RadioLib
// access sits inside an SPI transaction, which holds the bus lock.
namespace {

SX1262* gRadio = nullptr;
volatile bool gDio1 = false;
bool gUp = false;

void IRAM_ATTR onDio1() { gDio1 = true; }

void armRx() {
  gDio1 = false;
  gRadio->startReceive();
}

}  // namespace

namespace board {

bool hasLora() { return true; }

bool loraBegin(const LoraParams& p) {
  if (!gRadio) gRadio = new SX1262(new Module(tdeck::LORA_CS, tdeck::LORA_DIO1, tdeck::LORA_RST,
                                              tdeck::LORA_BUSY, SPI));
  gUp = false;
  int st = gRadio->begin(p.mhz, p.bwKhz, p.sf, p.cr, p.syncWord, p.txDbm, p.preamble,
                         tdeck::LORA_TCXO_V);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setDio2AsRfSwitch(true);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setCurrentLimit(140.0f);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setOutputPower(p.txDbm);
  if (st == RADIOLIB_ERR_NONE) st = gRadio->setCRC(true);
  if (st != RADIOLIB_ERR_NONE) {
    Serial.printf("[lora] init failed %d\n", st);
    return false;
  }
  gRadio->setPacketReceivedAction(onDio1);
  armRx();
  gUp = true;
  Serial.printf("[lora] ok %.3f MHz SF%u BW%g\n", (double)p.mhz, (unsigned)p.sf, (double)p.bwKhz);
  return true;
}

bool loraSend(const uint8_t* data, size_t n) {
  if (!gUp || n == 0 || n > 255) return false;
  const int st = gRadio->transmit(data, n);
  armRx();
  if (st != RADIOLIB_ERR_NONE) Serial.printf("[lora] tx failed %d\n", st);
  return st == RADIOLIB_ERR_NONE;
}

size_t loraReceive(uint8_t* buf, size_t cap, int16_t* rssi) {
  if (!gUp || !gDio1) return 0;
  gDio1 = false;
  const size_t len = gRadio->getPacketLength();
  if (len == 0 || len > cap) {
    armRx();
    return 0;
  }
  const int st = gRadio->readData(buf, len);
  if (rssi) *rssi = (int16_t)gRadio->getRSSI();
  armRx();
  return st == RADIOLIB_ERR_NONE ? len : 0;
}

}  // namespace board

#endif  // BOARD_TDECK
