/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : 第四次作业 —— 引脚宏定义与全局句柄
  *
  *   舵机 PWM   PA0  (TIM2_CH1)
  *   按键 +15°  PA1  (输入上拉，按下为低)
  *   按键 -15°  PA2  (输入上拉，按下为低)
  *   OLED SCL   PB8  (软件 IIC，开漏)
  *   OLED SDA   PB9  (软件 IIC，开漏)
  *   串口 TX    PA9  (USART1，接 CH340 的 RX)
  *   串口 RX    PA10 (USART1，接 CH340 的 TX)
  *   板载 LED   PC13 (低电平点亮，心跳用)
  *   SWD        PA13 / PA14（绝对占用）
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void Error_Handler(void);

/* Private defines -----------------------------------------------------------*/
/* 舵机信号：TIM2 通道 1，复用推挽输出 */
#define SERVO_PWM_Pin GPIO_PIN_0
#define SERVO_PWM_GPIO_Port GPIOA

/* 进阶 A：两个按键，输入上拉，按下接地 */
#define KEY_ADD_Pin GPIO_PIN_1
#define KEY_ADD_GPIO_Port GPIOA
#define KEY_SUB_Pin GPIO_PIN_2
#define KEY_SUB_GPIO_Port GPIOA

/* OLED：软件 IIC，开漏输出 */
#define OLED_SCL_Pin GPIO_PIN_8
#define OLED_SCL_GPIO_Port GPIOB
#define OLED_SDA_Pin GPIO_PIN_9
#define OLED_SDA_GPIO_Port GPIOB

/* 板载 LED：低电平点亮 */
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
