#include "main.hpp"
#include "ssd1306.hpp"

I2C_HandleTypeDef hi2c1;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);

// Factory calibration addresses (ADC readings at 30 C and 110 C)
constexpr uint32_t TEMP30_CAL_ADDR  = 0x1FFF7A2C;
constexpr uint32_t TEMP110_CAL_ADDR = 0x1FFF7A2E;

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_I2C1_Init();

  // OLED Display initialization
  SSD1306_Init(&hi2c1);

  SSD1306_SetCursor(0, 0);
  SSD1306_WriteString("Hello STM32!", 1);

  SSD1306_SetCursor(0, 16);
  SSD1306_WriteString("Count:", 2);

  SSD1306_Update();

  // ADC Clock Enable (must happen before touching ADC registers)
  RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

  // Make sure the ADC is off while configuring
  ADC1->CR2 &= ~ADC_CR2_ADON;

  ADC->CCR &= ~ADC_CCR_ADCPRE;        // clear
  ADC->CCR |= ADC_CCR_ADCPRE_0;       // 01 = PCLK2 / 4

  // Route the temperature sensor to channel 18 (VBAT shares IN18, so it must be off)
  ADC->CCR &= ~ADC_CCR_VBATE;         // VBAT off
  ADC->CCR |= ADC_CCR_TSVREFE;        // temperature sensor + VREFINT on

  // Sampling time for channel 18: SMPR1 (channels 10-18), SMP18 = bits 26:24
  // 111 = 480 cycles (temp sensor needs at least 10 us)
  ADC1->SMPR1 &= ~ADC_SMPR1_SMP18;
  ADC1->SMPR1 |= ADC_SMPR1_SMP18_0 | ADC_SMPR1_SMP18_1 | ADC_SMPR1_SMP18_2;

  // Regular sequence: 1 conversion, first (and only) channel = 18
  ADC1->SQR1 &= ~ADC_SQR1_L;          // L = 0000 -> 1 conversion
  ADC1->SQR3 &= ~ADC_SQR3_SQ1;        // clear SQ1
  ADC1->SQR3 |= (18U << ADC_SQR3_SQ1_Pos);

  // Defaults already give 12-bit (CR1 RES = 00), right-aligned, single mode,
  // software trigger. Cleared here to be explicit.
  ADC1->CR1 &= ~ADC_CR1_RES;
  ADC1->CR2 &= ~(ADC_CR2_ALIGN | ADC_CR2_CONT | ADC_CR2_EXTEN);

  // ADC Enable
  ADC1->CR2 |= ADC_CR2_ADON;

  // Stabilization delay (ADC ~3 us, temp sensor start-up ~10 us)
  HAL_Delay(1);

  const uint16_t cal30  = *reinterpret_cast<const volatile uint16_t*>(TEMP30_CAL_ADDR);
  const uint16_t cal110 = *reinterpret_cast<const volatile uint16_t*>(TEMP110_CAL_ADDR);
  const float slope = static_cast<float>(110 - 30) / static_cast<float>(cal110 - cal30);

  while (1)
  {
      SSD1306_Clear();
      SSD1306_SetCursor(0, 0);

      ADC1->SR &= ~ADC_SR_EOC;            // clear old flag
      ADC1->CR2 |= ADC_CR2_SWSTART;       // start regular conversion
      while (!(ADC1->SR & ADC_SR_EOC)) {}

      const uint16_t raw = static_cast<uint16_t>(ADC1->DR);
      SSD1306_WriteString("Temperature: ", 1);

      const float temp = (static_cast<float>(raw) - static_cast<float>(cal30)) * slope + 30.0f;
      SSD1306_SetCursor(0, 20);
      SSD1306_WriteFloat(celciusToFaren(temp), 4, 2);

      SSD1306_Update();
      HAL_Delay(200);
  }
}


void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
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
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
float celciusToFaren(float temp_c) {
  return temp_c*9/5 + 32.0f;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)   // already declared extern "C" in main.h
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
