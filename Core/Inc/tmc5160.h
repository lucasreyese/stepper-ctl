/**
  ******************************************************************************
  * @file    tmc5160.h
  * @brief   Minimal TMC5160 SPI driver (motion controller + ramp generator)
  *
  * Wiring (this project):
  *   PA5 -> SCK,  PA6 -> SDO (MISO),  PA7 -> SDI (MOSI)
  *   PC7 -> CSN (software chip select, active low)
  *   PB6 -> DRV_ENN (driver enable, active low)
  *
  * The TMC5160 uses 40-bit SPI datagrams in SPI Mode 3 (CPOL=1, CPHA=1):
  *   byte 0      : register address (bit7 = 1 for write)
  *   bytes 1..4  : 32-bit data, MSB first
  * Read data is pipelined: it is returned during the *next* datagram, so a
  * register read requires two transfers.
  ******************************************************************************
  */

#ifndef TMC5160_H
#define TMC5160_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* -------------------- Register addresses -------------------- */
#define TMC5160_REG_GCONF         0x00
#define TMC5160_REG_GSTAT         0x01
#define TMC5160_REG_IOIN          0x04  /* bits 31:24 = chip version (0x30) */
#define TMC5160_REG_GLOBALSCALER  0x0B
#define TMC5160_REG_IHOLD_IRUN    0x10
#define TMC5160_REG_TPOWERDOWN    0x11
#define TMC5160_REG_TSTEP         0x12
#define TMC5160_REG_TPWMTHRS      0x13
#define TMC5160_REG_RAMPMODE      0x20
#define TMC5160_REG_XACTUAL       0x21
#define TMC5160_REG_VACTUAL       0x22
#define TMC5160_REG_VSTART        0x23
#define TMC5160_REG_A1            0x24
#define TMC5160_REG_V1            0x25
#define TMC5160_REG_AMAX          0x26
#define TMC5160_REG_VMAX          0x27
#define TMC5160_REG_DMAX          0x28
#define TMC5160_REG_D1            0x2A
#define TMC5160_REG_VSTOP         0x2B
#define TMC5160_REG_XTARGET       0x2D
#define TMC5160_REG_SW_MODE       0x34
#define TMC5160_REG_RAMP_STAT     0x35
#define TMC5160_REG_CHOPCONF      0x6C
#define TMC5160_REG_DRV_STATUS    0x6F
#define TMC5160_REG_PWMCONF       0x70

#define TMC5160_WRITE_FLAG        0x80

/* RAMPMODE values */
#define TMC5160_MODE_POSITION     0
#define TMC5160_MODE_VEL_POS      1
#define TMC5160_MODE_VEL_NEG      2
#define TMC5160_MODE_HOLD         3

/* RAMP_STAT bits */
#define TMC5160_RS_POSITION_REACHED  (1u << 9)
#define TMC5160_RS_VZERO             (1u << 10)

/* SPI status byte bits (first byte returned in every datagram) */
#define TMC5160_SPI_RESET_FLAG       (1u << 0)
#define TMC5160_SPI_DRIVER_ERROR     (1u << 1)
#define TMC5160_SPI_SG2              (1u << 2)
#define TMC5160_SPI_STANDSTILL       (1u << 3)
#define TMC5160_SPI_POSITION_REACHED (1u << 5)

/* Expected IOIN version field for TMC5160 */
#define TMC5160_VERSION           0x30

/* Full steps * 256 microsteps: one revolution of a 1.8 deg motor */
#define TMC5160_USTEPS_PER_REV    (200 * 256)

/* -------------------- API -------------------- */

/**
 * Write a 32-bit value to a TMC5160 register.
 * Returns the SPI status byte clocked out during the transfer.
 */
uint8_t  tmc5160_write(uint8_t reg, uint32_t value);

/**
 * Read a 32-bit value from a TMC5160 register (performs the required
 * two-datagram sequence). Optionally returns the SPI status byte.
 */
uint32_t tmc5160_read(uint8_t reg, uint8_t *spi_status);

/**
 * Configure chopper, motor current and ramp generator, zero the position
 * and enable the power stage (DRV_ENN low).
 * Returns HAL_OK if the chip answered with the expected version, else HAL_ERROR.
 */
HAL_StatusTypeDef tmc5160_init(void);

/** Command an absolute move (position mode, 256 usteps units). */
void tmc5160_move_to(int32_t position);

/** Current position in microsteps (signed). */
int32_t tmc5160_get_position(void);

/** True once the ramp generator reports position_reached. */
uint8_t tmc5160_position_reached(void);

/** Enable / disable the power stage via DRV_ENN (active low). */
void tmc5160_enable(uint8_t on);

#ifdef __cplusplus
}
#endif

#endif /* TMC5160_H */
