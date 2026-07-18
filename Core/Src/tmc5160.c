/**
  ******************************************************************************
  * @file    tmc5160.c
  * @brief   Minimal TMC5160 SPI driver implementation
  ******************************************************************************
  */

#include "tmc5160.h"
#include "main.h"

extern SPI_HandleTypeDef hspi1;

#define TMC_SPI_TIMEOUT_MS  10

/* ------------------------------------------------------------------ */
/* Low level: one 40-bit datagram, CSN framed                          */
/* ------------------------------------------------------------------ */
static uint8_t tmc5160_xfer(uint8_t addr, uint32_t data_in, uint32_t *data_out)
{
  uint8_t tx[5];
  uint8_t rx[5] = {0};

  tx[0] = addr;
  tx[1] = (uint8_t)(data_in >> 24);
  tx[2] = (uint8_t)(data_in >> 16);
  tx[3] = (uint8_t)(data_in >> 8);
  tx[4] = (uint8_t)(data_in);

  HAL_GPIO_WritePin(TMC_CSN_GPIO_Port, TMC_CSN_Pin, GPIO_PIN_RESET);
  HAL_SPI_TransmitReceive(&hspi1, tx, rx, sizeof(tx), TMC_SPI_TIMEOUT_MS);
  HAL_GPIO_WritePin(TMC_CSN_GPIO_Port, TMC_CSN_Pin, GPIO_PIN_SET);

  if (data_out != NULL)
  {
    *data_out = ((uint32_t)rx[1] << 24) | ((uint32_t)rx[2] << 16) |
                ((uint32_t)rx[3] << 8)  |  (uint32_t)rx[4];
  }
  return rx[0]; /* SPI status byte */
}

uint8_t tmc5160_write(uint8_t reg, uint32_t value)
{
  return tmc5160_xfer(reg | TMC5160_WRITE_FLAG, value, NULL);
}

uint32_t tmc5160_read(uint8_t reg, uint8_t *spi_status)
{
  uint32_t value = 0;
  uint8_t status;

  /* First datagram selects the register, second one clocks the data out */
  tmc5160_xfer(reg & 0x7F, 0, NULL);
  status = tmc5160_xfer(reg & 0x7F, 0, &value);

  if (spi_status != NULL)
  {
    *spi_status = status;
  }
  return value;
}

/* ------------------------------------------------------------------ */
/* Driver setup                                                        */
/* ------------------------------------------------------------------ */
void tmc5160_enable(uint8_t on)
{
  /* DRV_ENN is active low: low = power stage enabled */
  HAL_GPIO_WritePin(TMC_ENN_GPIO_Port, TMC_ENN_Pin,
                    on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

HAL_StatusTypeDef tmc5160_init(void)
{
  /* Sanity check: IOIN bits 31:24 must read the chip version (0x30) */
  uint32_t ioin = tmc5160_read(TMC5160_REG_IOIN, NULL);
  if ((ioin >> 24) != TMC5160_VERSION)
  {
    return HAL_ERROR;
  }

  /* Clear reset / error flags (write 1 to clear) */
  tmc5160_write(TMC5160_REG_GSTAT, 0x07);

  /* GCONF: defaults, spreadCycle mode */
  tmc5160_write(TMC5160_REG_GCONF, 0x00000000);

  /* CHOPCONF: TOFF=3, HSTRT=4, HEND=1, TBL=2, 256 microsteps, spreadCycle */
  tmc5160_write(TMC5160_REG_CHOPCONF, 0x000100C3);

  /* Motor current.
   * GLOBALSCALER scales the full-scale current (256 = 100%). 128 = 50% is a
   * safe starting point on typical breakout boards - raise it once the motor
   * moves reliably and you know your motor's current rating.
   * IHOLD_IRUN: IHOLDDELAY=6, IRUN=16/31, IHOLD=4/31 */
  tmc5160_write(TMC5160_REG_GLOBALSCALER, 128);
  tmc5160_write(TMC5160_REG_IHOLD_IRUN, (6u << 16) | (16u << 8) | 4u);
  tmc5160_write(TMC5160_REG_TPOWERDOWN, 10);

  /* Ramp generator: trapezoid with a gentle start segment.
   * Velocity unit is ~0.715 usteps/s per LSB at the internal ~12 MHz clock,
   * so VMAX=150000 is roughly 2 revs/s at 256 usteps on a 200-step motor. */
  tmc5160_write(TMC5160_REG_VSTART, 0);
  tmc5160_write(TMC5160_REG_A1,     1000);
  tmc5160_write(TMC5160_REG_V1,     50000);
  tmc5160_write(TMC5160_REG_AMAX,   500);
  tmc5160_write(TMC5160_REG_VMAX,   150000);
  tmc5160_write(TMC5160_REG_DMAX,   700);
  tmc5160_write(TMC5160_REG_D1,     1400);
  tmc5160_write(TMC5160_REG_VSTOP,  10);

  /* Position mode, current position = target = 0 */
  tmc5160_write(TMC5160_REG_RAMPMODE, TMC5160_MODE_POSITION);
  tmc5160_write(TMC5160_REG_XACTUAL,  0);
  tmc5160_write(TMC5160_REG_XTARGET,  0);

  tmc5160_enable(1);
  return HAL_OK;
}

/* ------------------------------------------------------------------ */
/* Motion                                                              */
/* ------------------------------------------------------------------ */
void tmc5160_move_to(int32_t position)
{
  tmc5160_write(TMC5160_REG_XTARGET, (uint32_t)position);
}

int32_t tmc5160_get_position(void)
{
  return (int32_t)tmc5160_read(TMC5160_REG_XACTUAL, NULL);
}

uint8_t tmc5160_position_reached(void)
{
  uint32_t ramp_stat = tmc5160_read(TMC5160_REG_RAMP_STAT, NULL);
  return (ramp_stat & TMC5160_RS_POSITION_REACHED) ? 1 : 0;
}
