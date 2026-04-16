#include "main.h"

/* Variabel Global */
TIM_HandleTypeDef htim3;
DMA_HandleTypeDef hdma_tim3_ch1_trig;

// --- SEKARANG 12 LED ---
#define MAX_LED 12
uint8_t ledData[MAX_LED][3];
uint16_t pwmData[(24 * MAX_LED) + 60];

/* Prototipe Fungsi */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
void Error_Handler(void);

/* --- FUNGSI KIRIM DATA WS2812 --- */
void WS2812_Send(void) {
    uint32_t indx = 0;
    for (int i = 0; i < MAX_LED; i++) {
        // Format WS2812: Green - Red - Blue
        uint32_t color = ((ledData[i][1] << 16) | (ledData[i][0] << 8) | (ledData[i][2]));
        for (int j = 23; j >= 0; j--) {
            // Berdasarkan ARR 144:
            // Logika 1: ~66% Duty Cycle (96)
            // Logika 0: ~33% Duty Cycle (48)
            if (color & (1 << j)) pwmData[indx++] = 96;
            else pwmData[indx++] = 48;
        }
    }
    // Reset Pulse (Sangat penting agar LED tahu pengiriman data selesai)
    for (int i = 0; i < 60; i++) pwmData[indx++] = 0;

    HAL_TIM_PWM_Start_DMA(&htim3, TIM_CHANNEL_1, (uint32_t *)pwmData, indx);
}

/* --- MAIN PROGRAM --- */
int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_TIM3_Init();

    while (1) {
        // Tanda program jalan: LD2 (Lampu Hijau Board) Nyala
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

        // Efek: Putih (Brightness sedang agar aman)
        for (int i = 0; i < MAX_LED; i++) {
            ledData[i][0] = 100; // Red
            ledData[i][1] = 100; // Green
            ledData[i][2] = 100; // Blue
        }
        WS2812_Send();
        HAL_Delay(1000); // Nyala 1 detik

        // Tanda program jalan: LD2 Mati
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

        // Efek: Matikan semua LED
        for (int i = 0; i < MAX_LED; i++) {
            ledData[i][0] = 0; ledData[i][1] = 0; ledData[i][2] = 0;
        }
        WS2812_Send();
        HAL_Delay(1000); // Mati 1 detik
    }
}

/* --- KONFIGURASI SISTEM --- */

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 144;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4);
}

static void MX_TIM3_Init(void) {
    TIM_OC_InitTypeDef sConfigOC = {0};
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 0;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 144-1; // Period untuk 800kHz pada 72MHz (APB1)
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim3);
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1);
}

static void MX_DMA_Init(void) {
    __HAL_RCC_DMA1_CLK_ENABLE();
    HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
}

static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    // Inisialisasi PA5 (LD2)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void Error_Handler(void) {
    __disable_irq();
    while (1) {}
}
