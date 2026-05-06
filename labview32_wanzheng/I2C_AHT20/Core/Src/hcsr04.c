#include "hcsr04.h"
#include "gpio.h"
#include "tim.h"

// 静态变量，只在本文
static uint8_t echo_flag = 0;
static uint16_t rising_cnt = 0;
static uint16_t falling_cnt = 0;

void HCSR04_Init(void)
{
    // 确保Trig引脚为低电平
    HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_RESET);
}

float HCSR04_GetDistance(void)
{
    float distance = 0;

    // 1. 触发
    HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, 1);
    HAL_Delay(5);
    HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, 0);

    // 2. 清零
    rising_cnt = 0;
    falling_cnt = 0;
    echo_flag = 0;
    __HAL_TIM_SET_COUNTER(&htim1, 0);

    // 3. 开始捕获
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim1, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
    HAL_TIM_IC_Start_IT(&htim1, TIM_CHANNEL_3);

    // 4. 等待完成
    for (uint16_t i = 0; i < 150; i++)
    {
        if (rising_cnt != 0 && falling_cnt != 0)
        {
            // 计算距离
            distance = (falling_cnt - rising_cnt) * 0.017;
            break;
        }
        HAL_Delay(1);
    }

    // 5. 停止捕获
    HAL_TIM_IC_Stop_IT(&htim1, TIM_CHANNEL_3);

    // 6. 限制范围
    if (distance > 400) distance = 400;
    if (distance < 0) distance = 0;

    return distance;
}

// 中断回调函数（放在这里，不要在main.c中再定义）
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim1 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_3)
    {
        // 捕获到上升沿
        if (!echo_flag)
        {
            rising_cnt = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_3);
            echo_flag = 1;
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_FALLING);
        }
        // 捕获到下降沿
        else
        {
            falling_cnt = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_3);
            echo_flag = 0;
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
        }
    }
}










