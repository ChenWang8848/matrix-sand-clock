#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// MPU6050 平装，X 指向屏幕右侧，Z 朝上。0=X 1=Y 2=Z
#define RIGHT_AXIS 0
#define RIGHT_SIGN (-1)
#define DOWN_AXIS 2
#define DOWN_SIGN (-1)
#define NTP_SERVER1   "ntp.aliyun.com"
#define NTP_SERVER2   "pool.ntp.org"
#define NTP_SERVER3   "time.nist.gov"
#define GMT_OFFSET_SEC (8 * 3600)  // UTC+8
#define DAYLIGHT_OFFSET_SEC 0

// ==============================================================================
// 硬件引脚分配 (与实物接线图严格一致)
// ==============================================================================
// 1. 点阵屏 (HT1632C)
#define PIN_CS        D5   // GPIO14 (片选)
#define PIN_WR        D6   // GPIO12 (写时钟)
#define PIN_DATA      D7   // GPIO13 (串行数据)

// 2. 触摸按键 (TTP223)
#define PIN_TOUCH     D0   // GPIO16 (触摸输入)

// 3. 拾音麦克风 (MAX9814)
#define PIN_MIC       A0   // ADC0 (模拟音频输入，偏置约 1.23V)

// 4. 姿态传感器 (MPU-6050)
#define PIN_SCL       D1   // GPIO5 (I2C 时钟)
#define PIN_SDA       D2   // GPIO4 (I2C 数据)

// 5. 调试指示灯 (板载蓝色 LED)
#define PIN_LED       LED_BUILTIN // GPIO2 (D4，低电平点亮)

// ==============================================================================
// 运行模式枚举
// ==============================================================================
enum GadgetMode {
    MODE_CLOCK = 0, // 模式 1：网络/本地时钟模式
    MODE_AUDIO = 1, // 模式 2：MAX9814 拾音音浪律动模式
    MODE_FLUID = 2, // 模式 3：MPU6050 重力流体/重力沙物理模拟
    MODE_SAND = 3,
    MODE_COUNT = 4
};

#endif // CONFIG_H

