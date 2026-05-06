/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "string.h"
#include "oled.h"
#include "aht20.h"
#include "hcsr04.h"
#include "sw420.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 蜂鸣器相关变量
uint8_t beep_enable = 0;      // 蜂鸣器使能标志
uint8_t beep_manual_control = 0;  // 0=自动模式（温度控制），1=手动开，2=手动关
uint8_t beep_manual_on = 0;     //上位机使能蜂鸣器标志
uint32_t last_beep_toggle = 0; // 上次切换时间
uint8_t beep_state = 0;        // 当前蜂鸣器状态（0=停，1=响）
// 串口接收相关变量
uint8_t rx_buffer;              // 接收缓冲区
//uint8_t rx_complete = 0;        // 接收完成标志
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 蜂鸣器初始化
void BEEP_Init(void)
{
    // 启动PWM
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
    // 初始设为0占空比（不响）
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, 0);
}

// 设置蜂鸣器频率（Hz）
void BEEP_SetFreq(uint32_t freq)
{
    // 定时器时钟1MHz，所以周期 = 1MHz / freq
    uint32_t period = 1000000 / freq;
    if (period > 0 && period <= 65535)
    {
        __HAL_TIM_SET_AUTORELOAD(&htim4, period - 1);
        // 占空比50%
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, period / 2);
    }
}

// 蜂鸣器响
void BEEP_On(void)
{
    // 使用2.5kHz频率，听起来比较尖锐，报警效果好
    BEEP_SetFreq(2500);
}

// 蜂鸣器关
void BEEP_Off(void)
{
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, 0);
}

// 处理上位机指令
void Process_Command(uint8_t cmd)
{
    if (cmd == '1')
    {
    	// 上位机要求蜂鸣器一直响
		beep_manual_on = 1;
        BEEP_On();
        // 可选：发送确认信息
        HAL_UART_Transmit(&huart2, (uint8_t*)"BEEP ON\r\n", 9, 100);
    }
    else if (cmd == '2')
    {
    	// 上位机要求蜂鸣器关闭
		beep_manual_on = 0;
        BEEP_Off();
        HAL_UART_Transmit(&huart2, (uint8_t*)"BEEP OFF\r\n", 10, 100);
    }
}

// 温度报警处理（间歇响）
void Temperature_Alarm(float temperature)
{
//    static uint32_t last_beep_time = 0;
//    static uint8_t beep_active = 0;
//    uint32_t current_time = HAL_GetTick();
    // 如果上位机已经手动控制了蜂鸣器，温度报警不干扰
	if (beep_manual_on == 1)
	{
		// 手动开启状态，蜂鸣器已经响了，不需要温度报警
		return;
	}

	// 手动关闭状态，蜂鸣器不响
	if (beep_manual_on == 0)
	{
		// 自动模式：根据温度控制
		static uint32_t last_beep_time = 0;
		static uint8_t beep_active = 0;
		uint32_t current_time = HAL_GetTick();
    if (temperature > 25.0f)
    {
        // 温度超过30度，间歇报警（响300ms，停300ms）
        if (beep_active == 0 && (current_time - last_beep_time) >= 300)
        {
            BEEP_On();
            beep_active = 1;
            last_beep_time = current_time;
        }
        else if (beep_active == 1 && (current_time - last_beep_time) >= 300)
        {
            BEEP_Off();
            beep_active = 0;
            last_beep_time = current_time;
        }
    }
    else
    {
//        // 温度正常，关闭蜂鸣器
//        BEEP_Off();
//        beep_active = 0;
//        last_beep_time = 0;
    	// 如果上位机没有控制蜂鸣器，温度正常时关闭
		if (temperature <= 25.0f && beep_state == 0)
		{
			BEEP_Off();
			beep_active = 0;
		}
    }
}
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  MX_TIM1_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
  float temperature=0, humidity=0; // 温度和湿度变量
  float distance=0;//距离变量
  uint8_t vibrate=0;//震动变量
  char uart_buf[100];       // 要发送的字符串
  char message_temp[30];	// oled显示温度字符串
  char message_hum[30];		// oled显示湿度字符串
  char message_dis[30];     //oled显示距离变量
  char message_vib[30];     //oled显示震动变量
  AHT20_Init();
  HCSR04_Init();
  SW420_Init();
  BEEP_Init();
  // 开启串口接收中断（接收1个字节）
  HAL_UART_Receive_IT(&huart2, &rx_buffer, 1);

  HAL_Delay(20);
  OLED_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  // 读取温湿度
	  AHT20_Read(&temperature, &humidity);
	  //温度报警
	  Temperature_Alarm(temperature);
	  // 读取距离
	  distance=HCSR04_GetDistance();
	  // 读取温湿度
	  vibrate=SW420_IsVibrating();
	  // 打印温湿度
	  sprintf(uart_buf, "[%d,%.1f,%.1f,%1f \r\n", vibrate,distance,temperature, humidity);
	  // 串口发送
	  HAL_UART_Transmit(&huart2, (uint8_t *)uart_buf, strlen(uart_buf), HAL_MAX_DELAY);
	  // 5. OLED显示
	  sprintf(message_temp, "温度: %.1f", temperature);
	  sprintf(message_hum, "湿度: %.1f%%", humidity);
	  sprintf(message_dis, "距离: %.1f", distance);
	  sprintf(message_vib, "震动: %d", vibrate);

	  OLED_NewFrame();
	  OLED_PrintString(0, 0, message_temp, &font16x16, OLED_COLOR_NORMAL);
	  OLED_PrintString(0, 16, message_hum, &font16x16, OLED_COLOR_NORMAL);
	  OLED_PrintString(0, 32, message_dis, &font16x16, OLED_COLOR_NORMAL);
	  OLED_PrintString(0, 48, message_vib, &font16x16, OLED_COLOR_NORMAL);
	  OLED_ShowFrame();
	  // 延时 1 秒
	  HAL_Delay(1000);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
// 串口接收中断回调
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)
    {
        // 处理接收到的指令
        Process_Command(rx_buffer);

        // 重新开启接收中断
        HAL_UART_Receive_IT(&huart2, &rx_buffer, 1);
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
