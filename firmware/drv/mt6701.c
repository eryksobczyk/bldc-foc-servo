#include "mt6701.h"
#include "main.h"
#include <stdbool.h>
#include <stdint.h>

#define MT6701_FRAME_WORDS 2U

static SPI_HandleTypeDef *spi_handle;

void mt6701_init(SPI_HandleTypeDef *hspi) { spi_handle = hspi; }

bool mt6701_read_raw(uint16_t words[2])
{
    HAL_GPIO_WritePin(ENC_CSN_GPIO_Port, ENC_CSN_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef spi_receive_status =
        HAL_SPI_Receive(spi_handle, (uint8_t *)words, MT6701_FRAME_WORDS, 2);
    HAL_GPIO_WritePin(ENC_CSN_GPIO_Port, ENC_CSN_Pin, GPIO_PIN_SET);
    if (spi_receive_status == HAL_OK) {
        return true;
    }
    __HAL_SPI_DISABLE(spi_handle);
    HAL_SPIEx_FlushRxFifo(spi_handle);
    return false;
}