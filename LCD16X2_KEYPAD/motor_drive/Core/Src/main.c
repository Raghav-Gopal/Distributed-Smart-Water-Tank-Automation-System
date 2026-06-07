/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "string.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "keypad.h"
#include "lcd.h"
#include <stdio.h>
#include <stdlib.h>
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

ETH_TxPacketConfig TxConfig;
ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

ETH_HandleTypeDef heth;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;

PCD_HandleTypeDef hpcd_USB_OTG_FS;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ETH_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_USB_OTG_FS_PCD_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

char rx_char;
char rx_buffer[20];
uint8_t rx_index = 0;
int bt_value = 0;

// -------- STATES --------
typedef enum {
    MENU_MAIN,
    MENU_TANK,
    MENU_STATUS,
    MENU_SETTINGS,
    MENU_THRESH_SELECT,
    INPUT_MODE,
    CONFIRM_MODE,
    MENU_MOTOR
} UI_State;

UI_State state = MENU_MAIN;

// -------- VARIABLES --------
int menu_index = 0;
int current_tank = 0;
int safety_triggered = 0;
int water_level[2] = {65, 72};

int min_th[2] = {40, 45};
int max_th[2] = {80, 85};

int motor_state = 0;   // 0 OFF, 1 ON
int motor_mode = 0;    // 0 AUTO, 1 MANUAL

// -------- INPUT --------
int temp_value = 0;
int digit_count = 0;
int edit_min = 1;   // 1=Min, 0=Max


char *main_menu[] = {"Select Tank", "Status", "Settings"};
char *settings_menu[] = {"Threshold", "Motor Mode", "Back"};
char *th_menu[] = {"Set Min", "Set Max"};
char *motor_menu[] = {"Auto Mode", "Manual Mode"};

void display_menu(char **menu, int size)
{
    lcd_clear();

    lcd_put_cursor(0,0);
    lcd_send_string(">");
    lcd_send_string(menu[menu_index]);

    lcd_put_cursor(1,0);
    lcd_send_string(menu[(menu_index+1)%size]);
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
  MX_ETH_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  lcd_init();
  HAL_UART_Receive_IT(&huart2, &rx_char, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  char key = keypad_read();
	  	      char buf[16];

	  	      // -------- AUTO MOTOR CONTROL --------
	  	      if(motor_mode == 0) // AUTO
	  	      {
	  	          if(water_level[current_tank] < min_th[current_tank])
	  	              motor_state = 1;
	  	          else if(water_level[current_tank] >= max_th[current_tank])
	  	              motor_state = 0;
	  	      }

	  	    if(motor_mode == 1) // MANUAL
	  	    {
	  	        // 🔥 Safety cutoff (only once)
	  	        if(!safety_triggered && water_level[current_tank] >= max_th[current_tank])
	  	        {
	  	            motor_state = 0; // force OFF
	  	            safety_triggered = 1;
	  	        }
	  	    }

	  	  if(water_level[current_tank] < max_th[current_tank])
	  	  {
	  	      safety_triggered = 0;
	  	  }

	  	    if(motor_state)
	  	        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_SET); // ON
	  	    else
	  	        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_RESET);   // OFF

	  	      switch(state)
	  	      {
	  	      // ===== MAIN MENU =====
	  	      case MENU_MAIN:
	  	          display_menu(main_menu, 3);

	  	          if(key == '#') menu_index = (menu_index+1)%3;
	  	          else if(key == '*') menu_index = (menu_index+2)%3;

	  	          else if(key == '1')
	  	          {
	  	              if(menu_index == 0) state = MENU_TANK;
	  	              else if(menu_index == 1) state = MENU_STATUS;
	  	              else state = MENU_SETTINGS;

	  	              menu_index = 0;
	  	          }
	  	          break;

	  	      // ===== TANK SELECT =====
	  	      case MENU_TANK:
	  	          lcd_clear();

	  	          lcd_put_cursor(0,0);
	  	          sprintf(buf,">Tank %d", menu_index+1);
	  	          lcd_send_string(buf);

	  	          lcd_put_cursor(1,0);
	  	          sprintf(buf," Tank %d", ((menu_index+1)%2)+1);
	  	          lcd_send_string(buf);


	  	          if(key == '#' || key == '*') menu_index = (menu_index+1)%2;

	  	          else if(key == '1')
	  	          {
	  	        	current_tank = menu_index;
	  	            safety_triggered = 0; // reset safety for new tank
	  	              state = MENU_STATUS;
	  	          }
	  	          else if(key == '0') state = MENU_MAIN;
	  	          break;

	  	      // ===== STATUS =====
	  	      case MENU_STATUS:
	  	          lcd_clear();

	  	          lcd_put_cursor(0,0);
	  	          sprintf(buf,"T%d L:%d%%", current_tank+1, water_level[current_tank]);
	  	          lcd_send_string(buf);

	  	          lcd_put_cursor(1,0);
	  	          sprintf(buf,"M:%s Min:%d", motor_state?"ON":"OFF", min_th[current_tank]);
	  	          lcd_send_string(buf);

	  	        if(motor_mode == 1)
	  	        {
	  	            if(key == '1')
	  	            {
	  	                motor_state = 1;
	  	                safety_triggered = 1; // user override → disable safety
	  	            }

	  	            if(key == '0')
	  	            {
	  	                motor_state = 0;
	  	            }
	  	        }

	  	          if(key == '#')
	  	          {
	  	              lcd_clear();
	  	              lcd_put_cursor(0,0);
	  	              sprintf(buf,"Max:%d%%", max_th[current_tank]);
	  	              lcd_send_string(buf);

	  	              lcd_put_cursor(1,0);
	  	              sprintf(buf,"Mode:%s", motor_mode?"MAN":"AUTO");
	  	              lcd_send_string(buf);

	  	              HAL_Delay(800);
	  	          }

	  	          if(key == '*') state = MENU_MAIN;
	  	          break;

	  	      // ===== SETTINGS =====
	  	      case MENU_SETTINGS:
	  	          display_menu(settings_menu, 3);

	  	          if(key == '#') menu_index = (menu_index+1)%3;
	  	          else if(key == '*') menu_index = (menu_index+2)%3;

	  	          else if(key == '1')
	  	          {
	  	              if(menu_index == 0) state = MENU_THRESH_SELECT;
	  	              else if(menu_index == 1) state = MENU_MOTOR;
	  	              else state = MENU_MAIN;

	  	              menu_index = 0;
	  	          }
	  	          break;

	  	      // ===== THRESHOLD SELECT =====
	  	      case MENU_THRESH_SELECT:
	  	          display_menu(th_menu, 2);

	  	          if(key == '#' || key == '*') menu_index = (menu_index+1)%2;

	  	          else if(key == '1')
	  	          {
	  	              edit_min = (menu_index == 0);
	  	              temp_value = 0;
	  	              digit_count = 0;
	  	              state = INPUT_MODE;
	  	          }
	  	          else if(key == '0') state = MENU_SETTINGS;
	  	          break;

	  	      // ===== INPUT MODE =====
	  	      case INPUT_MODE:
	  	          lcd_clear();

	  	          lcd_put_cursor(0,0);
	  	          lcd_send_string(edit_min ? "Set Min:" : "Set Max:");

	  	          lcd_put_cursor(1,0);
	  	          sprintf(buf,"%d_", temp_value);
	  	          lcd_send_string(buf);

	  	          if(key >= '0' && key <= '9' && digit_count < 2)
	  	          {
	  	              temp_value = temp_value*10 + (key - '0');
	  	              digit_count++;
	  	          }
	  	          else if(key == '#') // direct save
	  	          {
	  	              if(edit_min)
	  	              {
	  	                  if(temp_value < max_th[current_tank])
	  	                      min_th[current_tank] = temp_value;
	  	                  else goto invalid;
	  	              }
	  	              else
	  	              {
	  	                  if(temp_value > min_th[current_tank])
	  	                      max_th[current_tank] = temp_value;
	  	                  else goto invalid;
	  	              }

	  	              state = MENU_SETTINGS;
	  	          }
	  	          else if(key == '*')
	  	          {
	  	              state = CONFIRM_MODE;
	  	          }
	  	          break;

	  	      // ===== CONFIRM MODE =====
	  	      case CONFIRM_MODE:
	  	          lcd_clear();

	  	          lcd_put_cursor(0,0);
	  	          sprintf(buf,"Save %d?", temp_value);
	  	          lcd_send_string(buf);

	  	          lcd_put_cursor(1,0);
	  	          lcd_send_string("1:Y 0:N");

	  	          if(key == '1')
	  	          {
	  	              if(edit_min)
	  	              {
	  	                  if(temp_value < max_th[current_tank])
	  	                      min_th[current_tank] = temp_value;
	  	                  else goto invalid;
	  	              }
	  	              else
	  	              {
	  	                  if(temp_value > min_th[current_tank])
	  	                      max_th[current_tank] = temp_value;
	  	                  else goto invalid;
	  	              }

	  	              state = MENU_SETTINGS;
	  	          }
	  	          else if(key == '0')
	  	          {
	  	              state = MENU_SETTINGS;
	  	          }
	  	          break;

	  	      // ===== MOTOR MODE =====
	  	      case MENU_MOTOR:
	  	    	lcd_clear();

	  	    	lcd_put_cursor(0,0);
	  	    	lcd_send_string(menu_index == 0 ? ">Auto Mode" : " Auto Mode");

	  	    	lcd_put_cursor(1,0);
	  	    	lcd_send_string(menu_index == 1 ? ">Manual Mode" : " Manual Mode");

	  	          if(key == '#' || key == '*') menu_index = (menu_index+1)%2;

	  	          else if(key == '1')
	  	          {
	  	              motor_mode = menu_index;
	  	              state = MENU_SETTINGS;
	  	          }
	  	          else if(key == '0') state = MENU_SETTINGS;
	  	          break;

	  	      // ===== INVALID =====
	  	      invalid:
	  	          lcd_clear();
	  	          lcd_put_cursor(0,0);
	  	          lcd_send_string("Invalid!");
	  	          HAL_Delay(800);
	  	          state = MENU_SETTINGS;
	  	          break;
	  	      }

	  	      HAL_Delay(150);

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ETH Initialization Function
  * @param None
  * @retval None
  */
static void MX_ETH_Init(void)
{

  /* USER CODE BEGIN ETH_Init 0 */

  /* USER CODE END ETH_Init 0 */

   static uint8_t MACAddr[6];

  /* USER CODE BEGIN ETH_Init 1 */

  /* USER CODE END ETH_Init 1 */
  heth.Instance = ETH;
  MACAddr[0] = 0x00;
  MACAddr[1] = 0x80;
  MACAddr[2] = 0xE1;
  MACAddr[3] = 0x00;
  MACAddr[4] = 0x00;
  MACAddr[5] = 0x00;
  heth.Init.MACAddr = &MACAddr[0];
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc = DMATxDscrTab;
  heth.Init.RxDesc = DMARxDscrTab;
  heth.Init.RxBuffLen = 1524;

  /* USER CODE BEGIN MACADDRESS */

  /* USER CODE END MACADDRESS */

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;
  /* USER CODE BEGIN ETH_Init 2 */

  /* USER CODE END ETH_Init 2 */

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

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  huart2.Init.BaudRate = 9600;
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
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief USB_OTG_FS Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_OTG_FS_PCD_Init(void)
{

  /* USER CODE BEGIN USB_OTG_FS_Init 0 */

  /* USER CODE END USB_OTG_FS_Init 0 */

  /* USER CODE BEGIN USB_OTG_FS_Init 1 */

  /* USER CODE END USB_OTG_FS_Init 1 */
  hpcd_USB_OTG_FS.Instance = USB_OTG_FS;
  hpcd_USB_OTG_FS.Init.dev_endpoints = 4;
  hpcd_USB_OTG_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_OTG_FS.Init.dma_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_OTG_FS.Init.Sof_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.vbus_sensing_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.use_dedicated_ep1 = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_OTG_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_OTG_FS_Init 2 */

  /* USER CODE END USB_OTG_FS_Init 2 */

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|GPIO_PIN_1|LD3_Pin|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(USB_PowerSwitchOn_GPIO_Port, USB_PowerSwitchOn_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : USER_Btn_Pin */
  GPIO_InitStruct.Pin = USER_Btn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USER_Btn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA4 PA5 PA6 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LD1_Pin PB1 LD3_Pin LD2_Pin */
  GPIO_InitStruct.Pin = LD1_Pin|GPIO_PIN_1|LD3_Pin|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PF11 PF12 PF13 */
  GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_PowerSwitchOn_Pin */
  GPIO_InitStruct.Pin = USB_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(USB_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_OverCurrent_Pin */
  GPIO_InitStruct.Pin = USB_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USB_OverCurrent_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART2)
    {
        if(rx_char == '\n')   // full number received
        {
            rx_buffer[rx_index] = '\0';
            bt_value = atoi(rx_buffer);
            rx_index = 0;

            // 🔥 UPDATE YOUR SYSTEM HERE

            // Example: update water level of current tank
            water_level[current_tank] = bt_value;

            // OR if you want to update threshold:
            // min_th[current_tank] = bt_value;
            // OR max_th[current_tank] = bt_value;

        }
        else
        {
            if(rx_index < sizeof(rx_buffer)-1)
            {
                rx_buffer[rx_index++] = rx_char;
            }
            else
            {
                rx_index = 0; // reset if overflow
            }
        }
        HAL_UART_Receive_IT(&huart2, &rx_char, 1);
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
