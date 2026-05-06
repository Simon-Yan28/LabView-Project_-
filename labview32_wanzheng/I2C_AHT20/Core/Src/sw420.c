#include "sw420.h"

void SW420_Init(void)
{
    // GPIO已在MX_GPIO_Init中配置为输入模式，这里只需要确保初始状态
    // 如果需要在代码中确认，可以读取一次状态丢弃初始值
    HAL_GPIO_ReadPin(VIBE_PORT, VIBE_PIN);
}

uint8_t SW420_IsVibrating(void)
{
    // 简单消抖：连续两次检测到高电平才认为是有效震动
    if(HAL_GPIO_ReadPin(VIBE_PORT, VIBE_PIN) == GPIO_PIN_SET)
    {
        HAL_Delay(10);  // 10ms消抖
        if(HAL_GPIO_ReadPin(VIBE_PORT, VIBE_PIN) == GPIO_PIN_SET)
            return 1;
    }
    return 0;
}
