#ifndef SERVO_H
#define SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*
 * SG90（180° 型）的脉宽与角度关系
 *   名义值：0.5ms -> 0°，1.5ms -> 90°，2.5ms -> 180°
 *   实际值：真实行程比标称窄，打满会顶限位、堵转发热
 *
 * 因为 PSC/ARR 已经把 1 个计数配成 1µs，所以 CCR 的数值就是脉宽（µs）。
 * 两端各留余量后取 550 ~ 2450 µs，中位仍是 1500 µs（90° 一点没偏）。
 */
#define SERVO_CCR_MIN 550U
#define SERVO_CCR_MAX 2450U

#define SERVO_ANGLE_MIN 0.0f
#define SERVO_ANGLE_MAX 180.0f

/** 启动 PWM 输出（只是把通道打开，角度用 Servo_SetAngle 改）。 */
void Servo_Init(void);

/** 角度 -> CCR（µs）。超出 0~180° 会自动限幅。 */
uint16_t Servo_AngleToCCR(float angle);

/** 把角度写进比较寄存器，立刻改变占空比（下一个 PWM 周期生效）。 */
void Servo_SetAngle(float angle);

#ifdef __cplusplus
}
#endif

#endif /* SERVO_H */
