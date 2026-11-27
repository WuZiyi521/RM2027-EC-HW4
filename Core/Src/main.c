/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    main.c
  * @brief   第四次作业：PWM 驱动 SG90 舵机定角定位
  *
  *   时钟树   HSE 8MHz -> PLL x9 -> SYSCLK 72MHz
  *            AHB  = 72MHz
  *            APB1 = 36MHz  (TIM2 挂在 APB1，分频≠1 时定时器时钟 x2 = 72MHz)
  *            APB2 = 72MHz
  *
  *   TIM2     72MHz / (71+1) = 1MHz  -> 1 个计数 = 1µs
  *            1MHz / (19999+1) = 50Hz -> 一个周期 = 20ms
  *            CCR 的数值 = 高电平的微秒数，所以 CCR 直接用 550~2450
  ******************************************************************************
  */
/* USER CODE END Header */

#include "app.h"
#include "gpio.h"
#include "main.h"
#include "usart.h"

TIM_HandleTypeDef htim2;

void SystemClock_Config(void);
static void MX_TIM2_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */
  App_Init();
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    App_Task();
    /* USER CODE END 3 */
  }
}

/**
  * @brief System clock: 8 MHz HSE -> PLL x9 -> 72 MHz.
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clock = {0};

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  osc.HSEState = RCC_HSE_ON;
  osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  osc.HSIState = RCC_HSI_ON;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK)
  {
    Error_Handler();
  }

  clock.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clock.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clock.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clock.APB1CLKDivider = RCC_HCLK_DIV2;
  clock.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clock, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 CH1 -> 50Hz PWM on PA0.
  *
  *   PSC = 71      : 72MHz / 72  = 1MHz，1 个计数正好 1µs
  *   ARR = 19999   : 1MHz / 20000 = 50Hz，一个周期正好 20ms
  *   于是 CCR 的数值就等于“高电平多少微秒”，0°~180° 直接是 550~2450。
  */
static void MX_TIM2_Init(void)
{
  TIM_ClockConfigTypeDef clock_source = {0};
  TIM_MasterConfigTypeDef master_config = {0};
  TIM_OC_InitTypeDef pwm_config = {0};

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 71;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }

  clock_source.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &clock_source) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }

  master_config.MasterOutputTrigger = TIM_TRGO_RESET;
  master_config.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &master_config) != HAL_OK)
  {
    Error_Handler();
  }

  pwm_config.OCMode = TIM_OCMODE_PWM1;
  pwm_config.Pulse = 1500;              /* 上电先给中位，1.5ms */
  pwm_config.OCPolarity = TIM_OCPOLARITY_HIGH;
  pwm_config.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &pwm_config, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
