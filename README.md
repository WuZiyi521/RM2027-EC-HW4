# RM-2027-电控培训-作业-王宇浩

姓名：王宇浩  
学号：20253007225

第四次作业使用 TIM2_CH1 在 PA0 输出 50 Hz PWM，驱动 SG90 完成定角序列和按键微调。

## 功能

- 自动循环 `0° → 45° → 90° → 135° → 180°`，每个角度保持 1 秒。
- PA1 每次增加 15°，PA2 每次减少 15°，范围限制在 0°～180°。
- 任意按键按下后停止自动序列，进入手动模式。
- OLED 显示目标角度、CCR 和脉宽；串口同步输出：

```text
Target= 90  CCR=1500  Pulse=1.500ms
```

## 接线

| 功能 | 连接 |
|---|---|
| SG90 信号 | PA0 |
| SG90 电源 | 独立 5V 电源 |
| SG90 GND | 独立电源 GND，并与 STM32 GND 相连 |
| PA1 / PA2 | 输入上拉，分别接 GND 触发 +15° / -15° |
| OLED SCL / SDA | PB8 / PB9 |
| OLED VCC / GND | 3.3V / GND |
| CH340 RX / TX | PA9 / PA10（交叉连接） |

舵机电流较大，不要从 STM32 板载 5V 取电。串口参数为 `115200 8N1`。

## PWM 参数

TIM2 时钟为 72 MHz：

```text
PSC = 71       → 计数频率 1 MHz
ARR = 19999    → PWM 频率 50 Hz
CCR = 550 + angle / 180 × (2450 - 550)
```

`stm32f1xx_hal_msp.c` 使用 `HAL_TIM_Base_MspInit()` 配置 TIM2 时钟和 PA0 复用。因为工程先调用 `HAL_TIM_Base_Init()`，如果把配置写在 `HAL_TIM_PWM_MspInit()`，后续 PWM 初始化会因句柄已处于 READY 状态而跳过该函数。

## 编译与烧录

```powershell
cmake -S . -B build -G Ninja
cmake --build build
```

串口 ISP 下载时，BOOT0 接 3.3V 后复位；下载完成接回 GND 再复位。

已验证：Flash `18,972 B`，RAM `2,224 B`。

## 演示

[552733635.mp4](./552733635.mp4)

参考 STM32CubeF1 V1.8.7、SG90 和 SSD1306 数据手册，以及江科大 STM32 教程。
