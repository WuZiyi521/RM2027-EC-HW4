#include "servo.h"

#include "main.h"

extern TIM_HandleTypeDef htim2;

void Servo_Init(void)
{
  /* 先把比较值放到中位，再开通道，避免上电瞬间甩一下 */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 1500U);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
}

/* 角度 -> CCR
 * 0° = 500us，180° = 2500us（名义值）
 * 因为 PSC/ARR 已配成 1 个计数 = 1us，所以 CCR 数值 = 脉宽(us)
 *
 * 两端各留余量的做法不是“把角度限成 2~178”，而是把 0~180° 整段
 * 线性映射到 550~2450us：
 *   0°   -> 550us
 *   90°  -> 1500us（中点不变，这一点很重要）
 *   180° -> 2450us
 * 这样角度和脉宽仍然是一一对应的直线，只是斜率从 11.11us/° 变成 10.56us/°，
 * 代价是两端各少约 4.5° 的行程，换来永远不顶限位。
 */
uint16_t Servo_AngleToCCR(float angle)
{
  if (angle < SERVO_ANGLE_MIN)
  {
    angle = SERVO_ANGLE_MIN;
  }
  if (angle > SERVO_ANGLE_MAX)
  {
    angle = SERVO_ANGLE_MAX;
  }

  return (uint16_t)((float)SERVO_CCR_MIN +
                    angle * (float)(SERVO_CCR_MAX - SERVO_CCR_MIN) / 180.0f +
                    0.5f);
}

void Servo_SetAngle(float angle)
{
  uint16_t ccr = Servo_AngleToCCR(angle);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ccr);
}
