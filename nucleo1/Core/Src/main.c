#include "main.h"
#include <string.h>
#include <stdio.h>

/* Handle Peripherals */
UART_HandleTypeDef huart1; // Komunikasi RS485 (PA9/PA10)
UART_HandleTypeDef huart2; // Monitor ke Laptop (PA2/PA3)

/* --- VARIABEL GLOBAL SLAVE --- */
char log_msg[100];
uint8_t slave_rx[8];

/**
 * Balasan Modbus Standar (Frame):
 * [0x01] = ID Slave
 * [0x03] = Fungsi Read Holding Register
 * [0x02] = Jumlah byte data yang dikirim (2 byte)
 * [0x00, 0x64] = Isi datanya (0x64 dalam desimal adalah 100)
 * [0xB9, 0xAF] = CRC (Segel pengaman Modbus)
 */
uint8_t slave_tx[] = {0x01, 0x03, 0x02, 0x00, 0x64, 0xB9, 0xAF};

/* Prototipe Fungsi (Deklarasi agar compiler tidak bingung) */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
void Error_Handler(void);

int main(void) {
  /* Inisialisasi dasar STM32 */
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();

  /* Pesan awal di monitor laptop */
  sprintf(log_msg, "SLAVE READY: Menunggu Master...\r\n");
  HAL_UART_Transmit(&huart2, (uint8_t*)log_msg, strlen(log_msg), 100);

  while (1) {
    // 1. MODE TERIMA (DE/RE LOW) - Standby dengerin kabel
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    // 2. TUNGGU REQUEST DARI MASTER (8 Byte)
    // HAL_MAX_DELAY artinya dia akan nunggu selamanya sampai Master kirim data
    if (HAL_UART_Receive(&huart1, slave_rx, 8, HAL_MAX_DELAY) == HAL_OK) {

        // 3. CEK APAKAH REQUEST INI UNTUK ID 1?
        if (slave_rx[0] == 0x01) {
            sprintf(log_msg, "SLAVE: Master manggil ID 1! Mengirim data 100...\r\n");
            HAL_UART_Transmit(&huart2, (uint8_t*)log_msg, strlen(log_msg), 100);

            HAL_Delay(10); // Jeda singkat agar hardware stabil

            // 4. MODE KIRIM (DE/RE HIGH) - Siap bicara
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
            HAL_UART_Transmit(&huart1, slave_tx, 7, 100);

            // 5. KEMBALI KE MODE TERIMA (DE/RE LOW)
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5); // LED Kedip kalau sukses jawab
        }
    }
  }
}

/* --- JEROAN STM32 (Fungsi Inisialisasi) --- */

void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  HAL_RCC_OscConfig(&RCC_OscInitStruct);
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}

static void MX_USART1_UART_Init(void) {
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  HAL_UART_Init(&huart1);
}

static void MX_USART2_UART_Init(void) {
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  HAL_UART_Init(&huart2);
}

static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  /* PA5 untuk LED, PA8 untuk RS485 DE/RE */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|GPIO_PIN_8, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void Error_Handler(void) {
  while (1) {}
}
