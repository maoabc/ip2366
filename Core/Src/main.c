/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "bm.h"
#include "keys.h"
#include "my_semihosting.h"
#include "stdlib.h"
#include "u8g2.h"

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
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

u8g2_t u8g2;

static uint8_t u8x8_gpio_and_delay_hw(u8x8_t *u8x8, uint8_t msg,
                                      uint8_t arg_int, void *arg_ptr) {
  switch (msg) {
  case U8X8_MSG_DELAY_MILLI: // delay arg_int * 1 milli second
    HAL_Delay(arg_int);
    break;
  default:
    break;
  }
  return 1;
}

#define DEVICE_ADDRESS 0x3C
#define TX_TIMEOUT 100

static uint8_t u8x8_byte_stm32_hw_i2c(u8x8_t *u8x8, uint8_t msg,
                                      uint8_t arg_int, void *arg_ptr) {
  /* u8g2/u8x8 will never send more than 32 bytes between START_TRANSFER and
   * END_TRANSFER */
  static uint8_t buffer[32];
  static uint8_t buf_idx;

  uint8_t *data;

  switch (msg) {
  case U8X8_MSG_BYTE_SEND:
    data = (uint8_t *)arg_ptr;
    while (arg_int > 0) {
      buffer[buf_idx++] = *data;
      data++;
      arg_int--;
    }
    break;
  case U8X8_MSG_BYTE_INIT:
    /* add your custom code to init i2c subsystem */
    break;
  case U8X8_MSG_BYTE_SET_DC:
    break;
  case U8X8_MSG_BYTE_START_TRANSFER:
    buf_idx = 0;
    break;
  case U8X8_MSG_BYTE_END_TRANSFER:
    if (HAL_I2C_Master_Transmit(&hi2c1, (DEVICE_ADDRESS << 1), buffer, buf_idx,
                                TX_TIMEOUT) != HAL_OK)
      return 0;
    break;
  default:
    return 0;
  }
  return 1;
}

static void enter_stop_mode(void) {
  u8g2_SetPowerSave(&u8g2, 1);
  HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
}

static void exit_stop_mode(void) {
  SystemClock_Config();
  u8g2_SetPowerSave(&u8g2, 0);
}

#define my_abs(_n) (((_n) < 0) ? -(_n) : (_n))

// 对电压进行格式化，只显示到小数点2位
#define formatVoltage(_buf, _vol)                                              \
  { snprintf(_buf, sizeof(_buf), "%d.%03dV", _vol / 1000, (_vol % 1000)); }

#define formatTemp(_buf, _temp)                                                \
  { snprintf(_buf, sizeof(_buf), "%d.%1d°C", _temp / 10, _temp % 10); }

#define formatPower(_buf, _power)                                              \
  {                                                                            \
    snprintf(_buf, sizeof(_buf), "%d.%02dW", (int16_t)((_power) / 100),        \
             (uint8_t)(my_abs(_power) % 100));                                 \
  }

#define SCREEN_HEIGHT 64
#define SCREEN_WIDTH 128
// 屏幕左右分成两份，左边显示电池组信息，右边显示快充信息
#define SUB_X 80

static void mainScreen(u8g2_t *u8g2, bat_info *info, dcdc_info *ip2366_info) {
#define START_X SUB_X + 3
#define LEFT 5
  char buf[32];
  u8g2_FirstPage(u8g2);
  do {
    u8g2_ClearBuffer(u8g2);
    u8g2_SetDrawColor(u8g2, 1);
    u8g2_uint_t posY = 0;

    // 屏幕左右分割线
    u8g2_DrawLine(u8g2, SUB_X, 0, SUB_X, 64);

    {
      u8g2_SetFont(u8g2, u8g2_font_7x14_tf);
      u8g2_uint_t head_height = u8g2_GetAscent(u8g2) - u8g2_GetDescent(u8g2);

      posY = head_height;

      // 左上温度
      formatTemp(buf, info->temp);
      u8g2_DrawUTF8(u8g2, LEFT, posY, buf);

      // 右上容量百分比
      {
        snprintf(buf, sizeof(buf), "%d%%", info->rsoc);
        u8g2_uint_t w = u8g2_GetUTF8Width(u8g2, buf);
        u8g2_DrawUTF8(u8g2, SUB_X - w - 3, posY, buf);
      }

      // 右边快充口状态
      {
        u8g2_DrawUTF8(u8g2, START_X, posY, "C1");

        if (ip2366_info->enable) {
          char *in_out=NULL;
          // 判断输入输出状态
          if (IP2366_CHG_EN(ip2366_info->state)) {
            in_out = "IN";
          } else if(IP2366_OUTPUT_EN(ip2366_info->state)){
            in_out = "OUT";
          }

          if (in_out) {
            // 输入/输出状态
            u8g2_uint_t w = u8g2_GetUTF8Width(u8g2, in_out);
            u8g2_DrawUTF8(u8g2, SCREEN_WIDTH - w, posY, in_out);
          }
        }
      }

      // 跳过几个像素
      posY += 3;
    }

    {
      // 电压，电流字体，小一些
      u8g2_SetFont(u8g2, u8g2_font_6x12_tf);
      u8g2_uint_t h = u8g2_GetAscent(u8g2) - u8g2_GetDescent(u8g2);

      posY += h;

      // 显示电压，转换为V
      formatVoltage(buf, info->voltage);
      u8g2_DrawUTF8(u8g2, LEFT, posY, buf);
      // 快充口电压
      if (ip2366_info->enable) {
        formatVoltage(buf, ip2366_info->sys_voltage);
        u8g2_DrawUTF8(u8g2, START_X, posY, buf);
      }

      posY += h;
      // 电流
      snprintf(buf, sizeof(buf), "%dmA", info->current);
      u8g2_DrawUTF8(u8g2, LEFT, posY, buf);
      // 快充口电流
      if (ip2366_info->enable) {
        snprintf(buf, sizeof(buf), "%dmA", my_abs(ip2366_info->sys_current));
        u8g2_DrawUTF8(u8g2, START_X, posY, buf);
      }
      // 额外增加些空间
      posY += 2;
    }
    {
      u8g2_SetFont(u8g2, u8g2_font_10x20_tf);
      u8g2_uint_t h = u8g2_GetAscent(u8g2) - u8g2_GetDescent(u8g2);

      // 忽略10mW以下的小数
      int32_t power = info->voltage * info->current / 10000;
      formatPower(buf, power);
      u8g2_DrawUTF8(u8g2, LEFT, posY + h, buf);

      if (ip2366_info->enable) {
        formatPower(buf, ip2366_info->sys_power);
        u8g2_SetFont(u8g2, u8g2_font_7x14_tf);
        u8g2_uint_t h = u8g2_GetAscent(u8g2) - u8g2_GetDescent(u8g2);
        u8g2_DrawUTF8(u8g2, START_X, posY + h, buf);
        // uint8_t n=(uint8_t)((power_2366/(float)my_abs(power))*100);
        // 测试用，显示效率
        // snprintf(buf, sizeof(buf), "%d%%", n);
        // u8g2_DrawUTF8(u8g2, START_X, posY+h+h, buf);
      }
    }

  } while (u8g2_NextPage(u8g2));
}

uint8_t stop_count = 10;

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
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
  /* USER CODE BEGIN 2 */

  smbus_ctx bq40z50_ctx;
  smbus_init(&bq40z50_ctx, GPIOA, SMBC_Pin, SMBD_Pin);

  ip2366_i2c_init();

  bat_info info = {0};
  dcdc_info ip2366_info = {0};

  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, u8x8_byte_stm32_hw_i2c,
                                         u8x8_gpio_and_delay_hw);

  /* Initialize Display */
  u8g2_InitDisplay(&u8g2);
  u8g2_SetPowerSave(&u8g2, 0);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    if (stop_count == 0) { // 计数为0,进入stop模式
      enter_stop_mode();
    }
    get_battery_info(&bq40z50_ctx,&info);
    get_ip2366_info(&ip2366_info);

    mainScreen(&u8g2, &info, &ip2366_info);

    stop_count--;
    HAL_Delay(1000);
  }
  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Configure the main internal regulator output voltage
   */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLLMUL_3;
  RCC_OscInitStruct.PLL.PLLDIV = RCC_PLLDIV_2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void) {

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x00402D42;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
    Error_Handler();
  }

  /** Configure Analogue filter
   */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK) {
    Error_Handler();
  }

  /** Configure Digital filter
   */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, SMBD_Pin | SMBC_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, SCL_2366_Pin | SDA_2366_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : SMBD_Pin SMBC_Pin */
  GPIO_InitStruct.Pin = SMBD_Pin | SMBC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : KEY1_Pin */
  GPIO_InitStruct.Pin = KEY1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(KEY1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : INT_2366_Pin */
  GPIO_InitStruct.Pin = INT_2366_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(INT_2366_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SCL_2366_Pin SDA_2366_Pin */
  GPIO_InitStruct.Pin = SCL_2366_Pin | SDA_2366_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI2_3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI2_3_IRQn);

  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == KEY1_Pin) {
    if (stop_count == 0) {
      exit_stop_mode();
    }
    // 只要有按键则重置计数
    stop_count = 10;
  } else if (GPIO_Pin == INT_2366_Pin) {
    if (stop_count == 0) { // stop模式下，而ip2366状态变化则唤醒
      exit_stop_mode();
    }
    // ip2366激活或者进入休眠都需要重置stop计数
    stop_count = 10;
    //        HAL_Delay(100);
  }
}

void HAL_SYSTICK_Callback(void) { key_scan(); }

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) {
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
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, sex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
