/* USER CODE BEGIN Header */
/**
 *
 * 	AUTORES: EDUARDO CORTES NAVARRO
 * 			     Diego Lopez Gonzalez
 *
 *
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
ADC_HandleTypeDef hadc;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;
TIM_HandleTypeDef htim9;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM2_Init(void);
static void MX_ADC_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
static void MX_TIM9_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#include <stdio.h>
#include <string.h>

enum e_angulos
{
	MenosNoventa=500,
	MenosTreinta=1100,
	MasTreinta=1800,
	MasNoventa=2500
};

enum e_estados
{
	automatico=1,
	manual=0
};

uint8_t estado = manual;
uint8_t direccion = 0;
uint32_t medidas[2] = {0};

void habilitar_interrupciones()
{
	EXTI->IMR |= (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) | (1 << 13);
}

void activar_trigger_antirrebote()
{
		HAL_TIM_Base_Start_IT(&htim9); //tim antirrebote

		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 15);//trigger a 15us
		HAL_TIM_OC_Start_IT(&htim2, TIM_CHANNEL_2);
		//HAL_TIM_PWM_Start_IT(&htim2, TIM_CHANNEL_3); //antirrebote
		//HAL_TIM_PWM_Start_IT(&htim2, TIM_CHANNEL_2); //trigger ultrasonidos
}

void EXTI0_IRQHandler(void)
{
	//quitar flag de interrupcion
	EXTI->PR |= (1 << 0);

	//quitar interrupcion local
	EXTI->IMR &= ~(1 << 0);

	//INICIAR TIMER ANTIRREBOTE (15ms)//mandar trigger ultrasonidos
	activar_trigger_antirrebote();

	//CAMBAIR ANGULO VARIABLE GLOBAL
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MenosNoventa); //cambiar valor ccr del pwm
}

void EXTI1_IRQHandler(void)
{
	EXTI->PR |= (1 << 1);
	EXTI->IMR &= ~(1 << 1);
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MenosTreinta);

	//htim2.Instance->CCR3 = 0;
	//htim2.Instance->CCR2 = 0;

	activar_trigger_antirrebote();
}

void EXTI2_IRQHandler(void)
{
	EXTI->PR |= (1 << 2);
	EXTI->IMR &= ~(1 << 2);
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasTreinta);

	//htim2.Instance->CCR3 = 0;
	//htim2.Instance->CCR2 = 0;

	activar_trigger_antirrebote();
}

void EXTI3_IRQHandler(void)
{
	EXTI->PR |= (1 << 3);
	EXTI->IMR &= ~(1 << 3);
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasNoventa);


	activar_trigger_antirrebote();
}

// boton placa cambair modo funcionamiento
void EXTI15_10_IRQHandler(void)
{
	//HAL_Delay(10);
	EXTI->PR |= (1 << 13);


	EXTI->IMR &= ~(1 << 13);
	HAL_TIM_Base_Start_IT(&htim9); //timer antirrebote

	if (estado == automatico)
		estado = manual;
	else
		estado = automatico;

	if (estado == automatico)
	{
		//quitar las interrupciones
		EXTI->IMR &= ~((1<<0)|(1<<1)|(1<<2)|(1<<3));

		HAL_TIM_Base_Start_IT(&htim3);
	}
	else
	{
		//volver a meter las interrupciones
		habilitar_interrupciones();

		HAL_TIM_Base_Stop_IT(&htim3); //parar base tiempos automatico

	}
}


// tiempo motor modo auto
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) //automatico
	{
		//iniciar adc
		HAL_ADC_Start_IT(&hadc);

		if (__HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MasNoventa)
		{
			__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasTreinta);
		}
		else if (__HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MenosNoventa)
		{
			__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MenosTreinta);
		}
		else if (__HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MasTreinta)
		{
			if (direccion)
				__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MenosTreinta);
			else
				__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasNoventa);
		}
		else if (__HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MenosTreinta)
		{
			if (direccion)
				__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MenosNoventa);
			else
				__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasTreinta);
		}
		else
			__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, MasTreinta);

		if (__HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MenosNoventa || __HAL_TIM_GET_COMPARE(&htim4, TIM_CHANNEL_1) == MasNoventa)
			direccion ^= 1;

		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 15);
		HAL_TIM_OC_Start_IT(&htim2, TIM_CHANNEL_2);//trigger ultrasonidos

	}
	else if(htim->Instance == TIM9) //antirrebote
	{
		HAL_TIM_Base_Stop(&htim9);
		habilitar_interrupciones();

	}
}

//callback adc
 void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *adc)
{
		 //coger valor conversion adc

		 uint32_t adc_val = HAL_ADC_GetValue(adc);
		 uint32_t tiempo = 1000 + (adc_val * 3000UL) / (4095);

		 //uint32_t tiempo1 = __HAL_TIM_GET_AUTORELOAD(&htim3);

		 __HAL_TIM_SET_AUTORELOAD(&htim3, tiempo - 1);
}


/*void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
	//tim2:  pwm del triger(channel 2) o del antirrebote(channel 3)
		if (htim->Instance == TIM2)
		{
			if (htim->Channel == TIM_CHANNEL_2)
			{
				HAL_TIM_PWM_Stop_IT(htim, TIM_CHANNEL_2);
				HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_1);
			}
			else if(htim->Channel == TIM_CHANNEL_3)
			{
				HAL_TIM_PWM_Stop_IT(htim, TIM_CHANNEL_3);
				habilitar_interrupciones();
			}
		}
}*/
//void HAL_TIM_OC_CaptureCallback(TIM_HandleTypeDef *htim)
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
	//tim2:  toc del triger(channel 2) o del antirrebote(channel 3)
	if (htim->Instance == TIM2)
	{
			HAL_TIM_OC_Stop_IT(htim, TIM_CHANNEL_2);
			HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_1);

		/*else if(htim->Channel == TIM_CHANNEL_3)
		{
			HAL_TIM_OC_Stop_IT(htim, TIM_CHANNEL_3);
			habilitar_interrupciones();
		}*/
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM2)
	{
		//ver si hay alguna forma de ver la polaridad del flanco de cuando se llama al tic
		if (!medidas[0])
		{
			//__HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
			medidas[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			//__HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
		}
		else
		{

			medidas[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
			HAL_TIM_IC_Stop_IT(htim, TIM_CHANNEL_1);
		}

		htim->Instance->CCR1 = 0;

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
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  MX_ADC_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_TIM9_Init();
  /* USER CODE BEGIN 2 */

  /*
   * La configuración y el uso de GPIOs y EXTIs debe realizarse mediante lectura y escritura
  en registros, no con funciones HAL.
  • Toda la funcionalidad estará implementada en una única aplicación.
  • La reacción ante los botones debe producirse por interrupción externa (EXTI), no
  mediante lectura continua.
  • El mecanismo de antirrebotes no debe bloquear la ejecución del microcontrolador. No
  se deben usar funciones como HAL_Delay() o similares.
  • La medida de la distancia se realizará preferiblemente usando un único temporizador,
  con los modos TOC y TIC.
  • El envío de mensajes o cualquier otra funcionalidad de ejecución lenta se implementará
  siempre en el programa principal, nunca en las rutinas de servicio.
   */

  /*
   * TIM2:
   * 	-TIC (PA0)
   * 		PWM (trigger) (pa1)
   */

  /*
   * TIM9:
   * 	-ANTIRREBOTE
   */

  /*
   * TIM3:
   * 	-BASE DE TIEMPOS
   */

  /*
   *  TIM4:
   *  	-PWM SERVOMOTOR (PB6)
   */

  /*
   *
   *  ADC : PA4
   */

  /*
   * BOTONES:
   * 	CAMBIO DE ANGULO:
   * 		PC0
   * 		PC1
   * 		PC2
   * 		PC3
   * 	CAMBIO DE MODO:
   * 		PC13 (BOTON PLACA)
   */


  /*
   * cuando debugueas funciona el cambio manual/automatico, sin debuguear no funciona
   */

  htim3.Instance->PSC = 31999;
  htim3.Instance->ARR = 999;
  htim9.Instance->ARR = 14;

  // ACTIVAR RELOJES GPIOS
  RCC->AHBENR |= (RCC_AHBENR_GPIOCEN | RCC_AHBENR_GPIOBEN | RCC_AHBENR_GPIOAEN) ;


  // CONFIGURACION DIGITAL INPUT (POR DEFECTO)
  GPIOC->MODER &= ~(3 << 0) | ~(3 << 1*2)| ~(3 << 2*2)| ~(3 << 3*2)| ~(3 << 13*2);


  // CONFIGURAR BOTONES CON INTERRUPCION (MIRAR EXTI Y IRQ) PC0,1,2,3
  EXTI->FTSR |= (1 << 0); // FLANCO DE BAJADA EN EXTI0
  EXTI->RTSR &= ~(1 << 0); // FLANCO SUBIDA DESCATIVAOD EXTI0
  SYSCFG->EXTICR[0] &= ~(0b1111 << 0); //LIMPIAR EXTI0
  SYSCFG->EXTICR[0] |= (0b0010 << 0); // CONFIGURAR PC0
  EXTI->IMR |= (1 << 0); //HABIULITA LOCALMENTE EXTI0
  NVIC->ISER[0] |= (1 << 6); //HABILITA EXTI0 EN EL NVIC (LAS IRQ)


  EXTI->FTSR |= (1 << 1) | (1 << 2) | (1 << 3) | (1 << 13);
  EXTI->RTSR &= ~(1 << 1) | ~(1 << 2) | ~(1 << 3);
  EXTI->RTSR &= ~(1 << 13);
  SYSCFG->EXTICR[0] &= ~(0b1111 << 4) | ~(0b1111 << 8) | ~(0b1111 << 12) | ~(0b1111 << 4);
  SYSCFG->EXTICR[0] |= (0b0010 << 4) | (0b0010 << 8) | (0b0010 << 12) /*| (2 << 4)*/;
  SYSCFG->EXTICR[3] |= (2 << 4); //pc13
  EXTI->IMR |= (1 << 1) | (1 << 2) | (1 << 3) | (1 << 13);
  NVIC->ISER[0] |= (1 << 7) | (1 << 8) | (1 << 9);
  NVIC->ISER[1] |= (1 << (40-32)); //HABILITA nvic 40

  // NVIC->ISER[0] |= (1<<6)|(1<<7)|(1<<8)|(1<<10); //un nvic de los de arriba falla y asi se corrige xd

   HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

   char buf[50];
   uint32_t calculo = 0;
   estado = manual;
   //HAL_TIM_Base_Start_IT(&htim3);

  while (1)
  {

	  if (medidas[0] && medidas[1])
	  {
		  calculo= ((medidas[1]-medidas[0])*32000) / 2000000;
		  sprintf(buf,"Contador %ld\n\r", calculo); // Formatear la cadena
		  HAL_UART_Transmit(&huart2,(uint8_t *)buf, strlen(buf), 0xFFFFFFFF);
		  medidas[0] = 0;
		  medidas[1] = 0;
	  }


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
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
  RCC_OscInitStruct.PLL.PLLDIV = RCC_PLL_DIV3;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC_Init(void)
{

  /* USER CODE BEGIN ADC_Init 0 */

  /* USER CODE END ADC_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC_Init 1 */

  /* USER CODE END ADC_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc.Instance = ADC1;
  hadc.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc.Init.Resolution = ADC_RESOLUTION_12B;
  hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc.Init.LowPowerAutoWait = ADC_AUTOWAIT_DISABLE;
  hadc.Init.LowPowerAutoPowerOff = ADC_AUTOPOWEROFF_DISABLE;
  hadc.Init.ChannelsBank = ADC_CHANNELS_BANK_A;
  hadc.Init.ContinuousConvMode = DISABLE;
  hadc.Init.NbrOfConversion = 1;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.DMAContinuousRequests = DISABLE;
  if (HAL_ADC_Init(&hadc) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_4CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC_Init 2 */

  /* USER CODE END ADC_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_IC_InitTypeDef sConfigIC = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 31;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_BOTHEDGE;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 15;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 31999;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 31;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 19999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = MenosTreinta;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * @brief TIM9 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM9_Init(void)
{

  /* USER CODE BEGIN TIM9_Init 0 */

  /* USER CODE END TIM9_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM9_Init 1 */

  /* USER CODE END TIM9_Init 1 */
  htim9.Instance = TIM9;
  htim9.Init.Prescaler = 31999;
  htim9.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim9.Init.Period = 14;
  htim9.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim9.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim9) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim9, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim9, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM9_Init 2 */

  /* USER CODE END TIM9_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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

#ifdef  USE_FULL_ASSERT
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
