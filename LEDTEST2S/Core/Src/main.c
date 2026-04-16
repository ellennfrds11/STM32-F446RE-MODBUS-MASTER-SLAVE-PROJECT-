#include "main.h"

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim3;
DMA_HandleTypeDef hdma_tim3_ch1_trig; // Nama disesuaikan dengan error project kamu

/* USER CODE BEGIN PV */
#define MAX_LED 13
#define PIXEL_DATA_LEN (24 * MAX_LED)
#define RESET_PULSE 50

uint8_t ledData[MAX_LED][3];
uint16_t pwmData[PIXEL_DATA_LEN + RESET_PULSE];
int datasentflag = 0;
/* USER CODE END PV */

/* Prototypes ----------------------------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
void Error_Handler(void);

/* USER CODE BEGIN 0 */
void Set_LED(int LEDnum, int Red, int Green, int Blue) {
    ledData[LEDnum][0] = Red;
    ledData[LEDnum][1] = Green;
    ledData[LEDnum][2] = Blue;
}

void WS2812_Send(void) {
    uint32_t indx = 0;
    uint32_t color;

    for (int i = 0; i < MAX_LED; i++) {
        color = ((ledData[i][1] << 16) | (ledData[i][0] << 8) | (ledData[i][2]));
        for (int j = 23; j >= 0; j--) {
            if (color & (1 << j)) pwmData[indx] = 92; // Logic 1 (ARR 144)
            else pwmData[indx] = 46; // Logic 0 (ARR 144)
            indx++;
        }
    }
    for (int i = 0; i < RESET_PULSE; i++) {
        pwmData[indx] = 0;
        indx++;
    }

    // Menggunakan variabel hdma_tim3_ch1_trig agar sinkron dengan file it.c
    HAL_TIM_PWM_Start_DMA(&htim3, TIM_CHANNEL_1, (uint32_t *)pwmData, indx);
    while (!datasentflag);
    datasentflag = 0;
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM3) {
        HAL_TIM_PWM_Stop_DMA(&htim3, TIM_CHANNEL_1);
        datasentflag = 1;
    }
}
/* USER CODE END 0 */

int main(void) {
  HAL_Init();
  SystemClock_Config(); // Jika error di sini, pastikan fungsi ini ada di bawah
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM3_Init();

  /* USER CODE BEGIN 2 */
  // Power up: Matikan dulu
  for (int i = 0; i < MAX_LED; i++) Set_LED(i, 0, 0, 0);
  WS2812_Send();
  HAL_Delay(100);
  /* USER CODE END 2 */

  while (1) {
    // EFEK TERANG: CYAN & WHITE STROBE
    for (int i = 0; i < MAX_LED; i++) Set_LED(i, 0, 255, 255); // Cyan terang
    WS2812_Send();
    HAL_Delay(500);

    for (int i = 0; i < MAX_LED; i++) Set_LED(i, 200, 200, 200); // Putih terang
    WS2812_Send();
    HAL_Delay(500);
  }
}

/* FUNGSI INISIALISASI STANDAR */

static void MX_TIM3_Init(void) {
  TIM_OC_InitTypeDef sConfigOC = {0};
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 144;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) Error_Handler();

  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
}

static void MX_DMA_Init(void) {
  __HAL_RCC_DMA1_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
}

static void MX_GPIO_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

// Fungsi dummy Error_Handler agar tidak undefined reference
void Error_Handler(void) {
  __disable_irq();
  while (1) {}
}

/* FUNGSI INI WAJIB ADA AGAR TIDAK ERROR */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 144; // Ini yang bikin ARR kamu 144
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}
/* PENTING: Jika build masih mengeluh "Undefined Reference to SystemClock_Config",
  copy-paste isi fungsi SystemClock_Config dari file main.c asli project kamu
  ke bagian paling bawah sini.
*/
