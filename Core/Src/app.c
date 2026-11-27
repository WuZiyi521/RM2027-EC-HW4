/*
 * app.c —— 第四次作业：PWM 驱动 SG90 舵机定角定位
 *
 *   必做：0° -> 45° -> 90° -> 135° -> 180°，每点停 1 秒，循环播放
 *   进阶 A：PA1 每次 +15°，PA2 每次 -15°，限制在 0°~180°
 *           一按按键就切到手动模式（序列停下），按复位回到自动序列
 *
 *   显示：OLED 三行 + 串口同样三行，只在数值变化时刷新
 *         （软件 IIC 全屏刷新要几十毫秒，反复刷会闪）
 */

#include "app.h"

#include "main.h"
#include "oled.h"
#include "servo.h"
#include "usart.h"

#include <stdio.h>
#include <string.h>

/* 序列参数 */
#define SEQ_COUNT        5U
#define SEQ_INTERVAL_MS  1000U   /* 每点停 1 秒 */
#define MANUAL_STEP_DEG  15.0f
#define KEY_DEBOUNCE_MS  20U

static const float s_sequence[SEQ_COUNT] = {0.0f, 45.0f, 90.0f, 135.0f, 180.0f};

/* ------------------------------------------------------------------ 状态 --- */
static struct
{
  float    target;        /* 当前目标角度 */
  uint8_t  seq_index;     /* 自动序列走到第几个点 */
  uint32_t next_step_ms;  /* 下一次换点的时间戳 */
  uint8_t  manual;        /* 0 = 自动序列，1 = 按键手动 */
  int16_t  reported;      /* 上一次显示/打印过的角度，-1 表示还没刷过 */
} s_state;

/* 按键：记录原始电平、消抖后的稳定电平、变化时刻 */
typedef struct
{
  GPIO_TypeDef *port;
  uint16_t      pin;
  uint8_t       raw;
  uint8_t       stable;
  uint32_t      change_ms;
} key_t;

static key_t s_keys[2] = {
  {KEY_ADD_GPIO_Port, KEY_ADD_Pin, 1U, 1U, 0U},
  {KEY_SUB_GPIO_Port, KEY_SUB_Pin, 1U, 1U, 0U}
};

/* ------------------------------------------------------------ printf 重定向 ---
 * GCC（CLion）重定向的是 _write，不是 Keil 那套 __io_putchar。
 * syscalls.c 里的 _write 是 weak 的，这里给一个强符号把它覆盖掉。
 */
int _write(int fd, char *ptr, int len)
{
  (void)fd;
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, 100U);
  return len;
}

/* ------------------------------------------------------------- 显示与打印 --- */
static void app_report(float angle)
{
  char line[24];
  const uint16_t ccr = Servo_AngleToCCR(angle);
  const int deg = (int)(angle + 0.5f);

  if ((int16_t)deg == s_state.reported)
  {
    return;   /* 数值没变，不刷屏也不刷串口 */
  }
  s_state.reported = (int16_t)deg;

  /* 第 1 行：目标角度，位宽固定 3 位 */
  (void)snprintf(line, sizeof(line), "Target:%03ddeg", deg);
  OLED_PrintLine(0U, line);

  /* 第 2 行：实际写进寄存器的值 */
  (void)snprintf(line, sizeof(line), "CCR   :%4d", (int)ccr);
  OLED_PrintLine(2U, line);

  /* 第 3 行：脉宽，拆成整数和小数两部分，避开浮点打印 */
  (void)snprintf(line, sizeof(line), "Pulse :%d.%03dms",
                 (int)(ccr / 1000U), (int)(ccr % 1000U));
  OLED_PrintLine(4U, line);

  /* 串口打同样三行内容（一行打完，方便和 OLED 对照） */
  printf("Target=%3d  CCR=%4d  Pulse=%d.%03dms\r\n",
         deg, (int)ccr, (int)(ccr / 1000U), (int)(ccr % 1000U));
}

/* --------------------------------------------------------------- 角度输出 --- */
static void app_apply(float angle)
{
  if (angle < SERVO_ANGLE_MIN)
  {
    angle = SERVO_ANGLE_MIN;
  }
  if (angle > SERVO_ANGLE_MAX)
  {
    angle = SERVO_ANGLE_MAX;
  }

  s_state.target = angle;
  Servo_SetAngle(angle);

  /* 板载 LED：自动序列里每走一步翻转一次，手动模式常亮 */
  if (s_state.manual)
  {
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
  }
  else
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
  }

  app_report(angle);
}

/* ------------------------------------------------------------------- 按键 --- */
/* 返回 1 表示检测到“按下”这个下降沿（已消抖）。全程不阻塞。 */
static uint8_t key_pressed(key_t *key)
{
  const uint8_t  raw = (HAL_GPIO_ReadPin(key->port, key->pin) == GPIO_PIN_SET) ? 1U : 0U;
  const uint32_t now = HAL_GetTick();

  if (raw != key->raw)
  {
    key->raw = raw;
    key->change_ms = now;
  }

  if ((now - key->change_ms) >= KEY_DEBOUNCE_MS && raw != key->stable)
  {
    key->stable = raw;
    if (raw == 0U)
    {
      return 1U;   /* 稳定在低电平 = 按下 */
    }
  }

  return 0U;
}

/* ------------------------------------------------------------- 序列推进 --- */
static void app_next_step(void)
{
  s_state.seq_index++;
  if (s_state.seq_index >= SEQ_COUNT)
  {
    s_state.seq_index = 0U;
  }

  s_state.next_step_ms = HAL_GetTick() + SEQ_INTERVAL_MS;
  app_apply(s_sequence[s_state.seq_index]);
}

/* ------------------------------------------------------------- 对外接口 --- */
void App_Init(void)
{
  (void)OLED_Init();          /* 屏幕没接也能跑，只是什么都看不见 */
  OLED_Clear();

  Servo_Init();               /* 打开 TIM2_CH1 的 PWM 输出，先停在中位 */

  s_state.manual = 0U;
  s_state.seq_index = 0U;
  s_state.reported = -1;

  app_apply(s_sequence[0]);   /* 上电先到 0° */
  s_state.next_step_ms = HAL_GetTick() + SEQ_INTERVAL_MS;
}

void App_Task(void)
{
  /* 进阶 A：加/减 15° */
  if (key_pressed(&s_keys[0]))
  {
    s_state.manual = 1U;
    app_apply(s_state.target + MANUAL_STEP_DEG);
  }

  if (key_pressed(&s_keys[1]))
  {
    s_state.manual = 1U;
    app_apply(s_state.target - MANUAL_STEP_DEG);
  }

  /* 必做：自动序列。一旦按过键就不再走序列，免得和按键抢角度 */
  if (!s_state.manual && HAL_GetTick() >= s_state.next_step_ms)
  {
    app_next_step();
  }
}
