#include "dht20.h"
#include "scheduler.h"

extern I2C_HandleTypeDef hi2c1;

static int32_t temp_x10 = 0, hum_x10 = 0;
static uint8_t valid = 0;

static uint8_t crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
    return crc;
}

void dht20_init(void) {
    uint8_t cmd = 0x71, status = 0;
    HAL_Delay(100);                             // power-up wait; fine once at start-up
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, &cmd, 1, 50);
    HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, &status, 1, 50);
    if ((status & 0x18) != 0x18) {
        // Not calibrated: re-initialise registers 0x1B, 0x1C, 0x1E (datasheet procedure).
        // Most modules pass the check above and never reach this branch. TODO: verify against the datasheet.
        uint8_t regs[3] = { 0x1B, 0x1C, 0x1E };
        for (uint8_t i = 0; i < 3; i++) {
            uint8_t w[3] = { regs[i], 0x00, 0x00 }, r[3];
            HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, w, 3, 50);
            HAL_Delay(5);
            HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, r, 3, 50);
            HAL_Delay(10);
            uint8_t back[3] = { (uint8_t)(0xB0 | regs[i]), r[1], r[2] };
            HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, back, 3, 50);
        }
    }
}

void dht20_start(void) {
    uint8_t cmd[3] = { 0xAC, 0x33, 0x00 };
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, 20) == HAL_OK)
        SCH_Add_Task(dht20_read, 10, 0);
}

void dht20_read(void) {
    uint8_t d[7];
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, d, 7, 20) != HAL_OK) return;
    if (d[0] & 0x80) return;
    if (crc8(d, 6) != d[6]) return;

    uint32_t raw_h = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
    uint32_t raw_t = ((uint32_t)(d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];

    hum_x10  = (int32_t)(((uint64_t)raw_h * 1000) >> 20);
    temp_x10 = (int32_t)(((uint64_t)raw_t * 2000) >> 20) - 500;
    valid = 1;
}

int32_t dht20_get_temperature(void) { return temp_x10; }
int32_t dht20_get_humidity(void)    { return hum_x10; }
uint8_t dht20_is_valid(void)        { return valid; }
