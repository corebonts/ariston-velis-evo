#pragma once
// Die temperature of the original ESP32, read the way OpenMQTTGateway does it.
//
// ESPHome's internal_temperature sensor does not force power to the SAR ADC block
// first, and on our chip it then returns the raw value 128, which ESPHome discards.
// The reading is uncalibrated: use it for trends, not absolute values.
// Raw 128 (53.3 °C) is not filtered here, because it is a real temperature once powered.
#include "esphome/core/hal.h"
#include "soc/sens_reg.h"
#include "soc/soc.h"

inline float read_chip_temperature() {
  // Saved and restored, so the Wi-Fi radio finds its own settings afterwards
  const uint32_t saved_wait = READ_PERI_REG(SENS_SAR_MEAS_WAIT2_REG);
  const uint32_t saved_ctrl = READ_PERI_REG(SENS_SAR_TSENS_CTRL_REG);

  SET_PERI_REG_BITS(SENS_SAR_MEAS_WAIT2_REG, SENS_FORCE_XPD_SAR, 3, SENS_FORCE_XPD_SAR_S);
  SET_PERI_REG_BITS(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_CLK_DIV, 10, SENS_TSENS_CLK_DIV_S);
  CLEAR_PERI_REG_MASK(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_POWER_UP);
  CLEAR_PERI_REG_MASK(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_DUMP_OUT);
  SET_PERI_REG_MASK(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_POWER_UP_FORCE);
  SET_PERI_REG_MASK(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_POWER_UP);
  esphome::delayMicroseconds(100);
  SET_PERI_REG_MASK(SENS_SAR_TSENS_CTRL_REG, SENS_TSENS_DUMP_OUT);
  esphome::delayMicroseconds(5);
  const uint32_t raw = GET_PERI_REG_BITS2(SENS_SAR_SLAVE_ADDR3_REG, SENS_TSENS_OUT, SENS_TSENS_OUT_S);

  WRITE_PERI_REG(SENS_SAR_TSENS_CTRL_REG, saved_ctrl);
  WRITE_PERI_REG(SENS_SAR_MEAS_WAIT2_REG, saved_wait);
  return (raw - 32) / 1.8f;
}
