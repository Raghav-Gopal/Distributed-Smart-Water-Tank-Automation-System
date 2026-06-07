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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lvgl.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
    int x_min, x_max;
    int y_min, y_max;
} TouchCalib;

TouchCalib calib;

//TouchCalib calib;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TOUCH_CS_GPIO GPIOB
#define TOUCH_CS_PIN  GPIO_PIN_8

#define TOUCH_IRQ_GPIO GPIOB
#define TOUCH_IRQ_PIN  GPIO_PIN_9

#define TOUCH_CS_LOW()  HAL_GPIO_WritePin(TOUCH_CS_GPIO, TOUCH_CS_PIN, GPIO_PIN_RESET)
#define TOUCH_CS_HIGH() HAL_GPIO_WritePin(TOUCH_CS_GPIO, TOUCH_CS_PIN, GPIO_PIN_SET)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart6;

/* USER CODE BEGIN PV */
//static uint32_t last_touch_time=0;
uint32_t last_tx = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART6_UART_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
bool touch_pressed(void);
uint16_t touch_read_x(void);
uint16_t touch_read_y(void);
uint16_t touch_read(uint8_t cmd);
#define RX_BUF_SIZE 32
#define RX_BUF_SIZE_APP 64

char rx_buf_app[RX_BUF_SIZE_APP];
uint8_t rx_byte_app;
uint8_t rx_index_app = 0;

// USART2 (Tank1)
char rx_buf1[RX_BUF_SIZE];
uint8_t rx_byte1;
uint8_t rx_index1 = 0;

// USART6 (Tank2)
char rx_buf2[RX_BUF_SIZE];
uint8_t rx_byte2;
uint8_t rx_index2 = 0;
void get_touch(int *x, int *y);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void LED_ON_ALL(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
}

void LED_OFF_ALL(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
}

//void init_calib_points()
//{
//    calib.scr_x[0] = 10;   calib.scr_y[0] = 10;     // TL
//    calib.scr_x[1] = 310;  calib.scr_y[1] = 10;     // TR
//    calib.scr_x[2] = 10;   calib.scr_y[2] = 230;    // BL
//    calib.scr_x[3] = 310;  calib.scr_y[3] = 230;    // BR
//    calib.scr_x[4] = 160;  calib.scr_y[4] = 120;    // Center
//}
//
//void draw_target(int x, int y)
//{
//    lv_obj_clean(lv_scr_act());
//
//    lv_obj_t *dot = lv_obj_create(lv_scr_act());
//    lv_obj_set_style_bg_color(dot, lv_color_hex(0xFF0000), 0);
//    lv_obj_set_style_border_width(dot, 0, 0);
//    lv_obj_set_size(dot, 10, 10);
//    lv_obj_align(dot, LV_ALIGN_TOP_LEFT, x, y);
//}

void wait_for_touch_release()
{
    while(touch_pressed())
    {
        lv_timer_handler();
        HAL_Delay(5);
    }
}

void wait_for_touch_press(int *x, int *y)
{
	int stable = 0;

	while(stable < 5)
	{
	    if(touch_pressed())
	        stable++;
	    else
	        stable = 0;

	    lv_timer_handler();
	    HAL_Delay(10);
	}

    HAL_Delay(50); // debounce

    int sum_x = 0, sum_y = 0;

    for(int i = 0; i < 10; i++)
    {
        sum_x += touch_read_x();
        sum_y += touch_read_y();
        HAL_Delay(5);
    }

    *x = sum_x / 10;
    *y = sum_y / 10;
}

//void run_touch_calibration()
//{
//    init_calib_points();
//
//    for(int i = 0; i < 5; i++)
//    {
//        draw_target(calib.scr_x[i], calib.scr_y[i]);
//
//        wait_for_touch_release();
//
//        int x, y;
//        wait_for_touch_press(&x, &y);
//
//        calib.raw_x[i] = x;
//        calib.raw_y[i] = y;
//        wait_for_touch_release();
//        HAL_Delay(300);
//    }

//    // compute bounds
//    calib.x_min = calib.raw_x[0];
//    calib.x_max = calib.raw_x[1];
//    calib.y_min = calib.raw_y[0];
//    calib.y_max = calib.raw_y[3];
//}

#define LCD_DATA_PORT GPIOE

#define WR_GPIO GPIOG
#define WR_PIN  GPIO_PIN_0

#define DC_GPIO GPIOG
#define DC_PIN  GPIO_PIN_1

#define RST_GPIO GPIOD
#define RST_PIN  GPIO_PIN_1

#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define WHITE   0xFFFF
#define BLACK   0x0000
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define GRAY    0x8410

static inline void LCD_WriteBus(uint16_t data)
{
    LCD_DATA_PORT->ODR = data;
}

static inline void LCD_WR_Pulse(void)
{
    HAL_GPIO_WritePin(WR_GPIO, WR_PIN, GPIO_PIN_RESET);
//    for(volatile int i=0;i<10;i++);
    HAL_GPIO_WritePin(WR_GPIO, WR_PIN, GPIO_PIN_SET);
}

void LCD_WriteCommand(uint16_t cmd)
{
    HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_RESET); // command

    LCD_WriteBus(cmd);
    LCD_WR_Pulse();
}

void LCD_WriteData(uint16_t data)
{
    HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_SET); // data

    LCD_WriteBus(data);
    LCD_WR_Pulse();
}

void LCD_Init(void)
{
    // Hardware reset
    HAL_GPIO_WritePin(RST_GPIO, RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(RST_GPIO, RST_PIN, GPIO_PIN_SET);
    HAL_Delay(120);

    LCD_WriteCommand(0x01); // Software reset
    HAL_Delay(120);

    LCD_WriteCommand(0x28); // Display OFF

    LCD_WriteCommand(0x3A); // Pixel format
    LCD_WriteData(0x55);    // 16-bit

    LCD_WriteCommand(0x36); // Memory Access Control
    LCD_WriteData(0x28);    // orientation (safe default)

    LCD_WriteCommand(0x11); // Sleep OUT
    HAL_Delay(120);
    LCD_WriteCommand(0x13); // Normal display mode
    LCD_WriteCommand(0x20); // Display inversion off
    LCD_WriteCommand(0x29); // Display ON
}

void LCD_SetWindow(uint16_t x1, uint16_t y1,
                   uint16_t x2, uint16_t y2)
{
    LCD_WriteCommand(0x2A);
    LCD_WriteData(x1 >> 8);
    LCD_WriteData(x1 & 0xFF);
    LCD_WriteData(x2 >> 8);
    LCD_WriteData(x2 & 0xFF);

    LCD_WriteCommand(0x2B);
    LCD_WriteData(y1 >> 8);
    LCD_WriteData(y1 & 0xFF);
    LCD_WriteData(y2 >> 8);
    LCD_WriteData(y2 & 0xFF);

    LCD_WriteCommand(0x2C);
}

void LCD_FillScreen(uint16_t color)
{
	LCD_SetWindow(0,0,319,239);

    HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_SET);

    for (uint32_t i = 0; i < 240UL * 320UL; i++)
    {
        LCD_WriteBus(color);
        LCD_WR_Pulse();
    }
}

void LCD_StartWrite(void)
{
    LCD_WriteCommand(0x2C);
}

static inline void LCD_PushColor(uint16_t color)
{
    LCD_DATA_PORT->ODR = color;
    WR_GPIO->BSRR = (uint32_t)WR_PIN << 16;
    WR_GPIO->BSRR = WR_PIN;
}

void LCD_FillRect(uint16_t x1, uint16_t y1,
                  uint16_t x2, uint16_t y2,
                  uint16_t color)
{
    LCD_SetWindow(x1,y1,x2,y2);
    HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_SET);

    uint32_t total = (x2-x1+1)*(y2-y1+1);

    while(total--)
    {
        LCD_PushColor(color);
    }
}

void my_flush_cb(lv_disp_drv_t *disp_drv,
                 const lv_area_t *area,
                 lv_color_t *color_p)
{
    int32_t width  = area->x2 - area->x1 + 1;
    int32_t height = area->y2 - area->y1 + 1;

    LCD_SetWindow(area->x1, area->y1, area->x2, area->y2);

    HAL_GPIO_WritePin(DC_GPIO, DC_PIN, GPIO_PIN_SET);

    for(int i = 0; i < width * height; i++)
    {
        LCD_DATA_PORT->ODR = color_p[i].full;

        WR_GPIO->BSRR = (uint32_t)WR_PIN << 16;
        WR_GPIO->BSRR = WR_PIN;
    }

    lv_disp_flush_ready(disp_drv);
}

// ===== SYSTEM STATE =====
typedef struct {
    int level;
    int min;
    int max;

    bool auto_enabled;
    bool empty_cmd;

} TankState;

typedef struct {
    TankState tank1;
    TankState tank2;

    bool pump1_on;
    bool pump2_on;

    bool solenoid1_on;
    bool solenoid2_on;

    bool system_auto_enabled;

} SystemState;

SystemState sys = {
    .tank1 = {
        .level = 65,
        .min = 30,
        .max = 80,
        .auto_enabled = true,
        .empty_cmd = false
    },
    .tank2 = {
        .level = 40,
        .min = 25,
        .max = 75,
        .auto_enabled = true,
        .empty_cmd = false
    },

    .pump1_on = true,
    .pump2_on = false,

    .solenoid1_on = false,
    .solenoid2_on = false,

    .system_auto_enabled = true
};
SystemState sys_display;
lv_obj_t *sw_empty1, *sw_empty2;
lv_obj_t *sw_auto1, *sw_auto2;
lv_obj_t *sw_global_auto;
// ===== SCREENS =====
lv_obj_t *screen_status;
lv_obj_t *screen_settings;
lv_obj_t *screen_ops;

// ===== STATUS SCREEN OBJECTS =====
lv_obj_t *bar1, *bar2;
lv_obj_t *label_t1, *label_t2;
lv_obj_t *pump1_led, *pump2_led;
lv_obj_t *pump1_label, *pump2_label;
lv_obj_t *sol1_led, *sol2_led;
lv_obj_t *sol1_label, *sol2_label;

// ===== SETTINGS =====
lv_obj_t *ta_min1, *ta_max1;
lv_obj_t *ta_min2, *ta_max2;
lv_obj_t *val_t1_min, *val_t1_max;
lv_obj_t *val_t2_min, *val_t2_max;

// ===== OPS =====
lv_obj_t *ops_label;

lv_color_t get_level_color(int level)
{
    if(level > 70) return lv_color_hex(0x00FF00);
    else if(level > 40) return lv_color_hex(0xFFFF00);
    else return lv_color_hex(0xFF0000);
}

void goto_settings(lv_event_t *e)
{
    lv_scr_load(screen_settings);
}

void goto_ops(lv_event_t *e)
{
    lv_scr_load(screen_ops);
}

void goto_status(lv_event_t *e)
{
    lv_scr_load(screen_status);
}

void global_auto_cb(lv_event_t *e)
{
    bool state = lv_obj_has_state(sw_global_auto, LV_STATE_CHECKED);
    sys.system_auto_enabled = state;
}

void create_status_screen()
{
    screen_status = lv_obj_create(NULL);

    // ===== Title =====
    lv_obj_t *title = lv_label_create(screen_status);
    lv_label_set_text(title, "Tank Status");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);

    // ===== Tank 1 (LEFT) =====
    label_t1 = lv_label_create(screen_status);
    lv_obj_align(label_t1, LV_ALIGN_TOP_LEFT, 10, 40);

    bar1 = lv_bar_create(screen_status);
    lv_obj_set_size(bar1, 140, 15);
    lv_obj_align(bar1, LV_ALIGN_TOP_LEFT, 10, 60);
    lv_bar_set_range(bar1, 0, 100);

    // ===== Tank 2 (RIGHT) =====
    label_t2 = lv_label_create(screen_status);
    lv_obj_align(label_t2, LV_ALIGN_TOP_RIGHT, -10, 40);

    bar2 = lv_bar_create(screen_status);
    lv_obj_set_size(bar2, 140, 15);
    lv_obj_align(bar2, LV_ALIGN_TOP_RIGHT, -10, 60);
    lv_bar_set_range(bar2, 0, 100);

    // ===== Pump 1 =====
    pump1_led = lv_led_create(screen_status);
    lv_obj_align(pump1_led, LV_ALIGN_TOP_LEFT, 10, 120);

    pump1_label = lv_label_create(screen_status);
    lv_label_set_text(pump1_label, "Pump1: ON");
    lv_obj_align(pump1_label, LV_ALIGN_TOP_LEFT, 40, 120);

    // ===== Pump 2 =====
    pump2_led = lv_led_create(screen_status);
    lv_obj_align(pump2_led, LV_ALIGN_TOP_LEFT, 10, 150);

    pump2_label = lv_label_create(screen_status);
    lv_label_set_text(pump2_label, "Pump2: OFF");
    lv_obj_align(pump2_label, LV_ALIGN_TOP_LEFT, 40, 150);




    // ===== Buttons (CREATE FIRST) =====
    lv_obj_t *btn_set = lv_btn_create(screen_status);
    lv_obj_set_size(btn_set, 100, 40);
    lv_obj_align(btn_set, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    lv_label_set_text(lv_label_create(btn_set), "Settings");

    lv_obj_t *btn_ops = lv_btn_create(screen_status);
    lv_obj_set_size(btn_ops, 100, 40);
    lv_obj_align(btn_ops, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
    lv_label_set_text(lv_label_create(btn_ops), "Ops");

    // ===== THEN ADD EVENTS =====
    lv_obj_add_event_cb(btn_set, goto_settings, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(btn_ops, goto_ops, LV_EVENT_CLICKED, NULL);

    // ===== Solenoid 1 =====
    sol1_led = lv_led_create(screen_status);
    lv_obj_align(sol1_led, LV_ALIGN_TOP_RIGHT, -10, 120);

    sol1_label = lv_label_create(screen_status);
    lv_label_set_text(sol1_label, "Sol1: OFF");
    lv_obj_align(sol1_label, LV_ALIGN_TOP_RIGHT, -80, 120);

    // ===== Solenoid 2 =====
    sol2_led = lv_led_create(screen_status);
    lv_obj_align(sol2_led, LV_ALIGN_TOP_RIGHT, -10, 150);

    sol2_label = lv_label_create(screen_status);
    lv_label_set_text(sol2_label, "Sol2: OFF");
    lv_obj_align(sol2_label, LV_ALIGN_TOP_RIGHT, -80, 150);
}


void slider_event_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    lv_obj_t *label = lv_event_get_user_data(e);

    int val = lv_slider_get_value(slider);

    // ===== TANK 1 =====
    if(slider == ta_min1)
    {
        if(val > sys.tank1.max)
            val = sys.tank1.max;

        sys.tank1.min = val;
        lv_slider_set_value(ta_min1, val, LV_ANIM_OFF);
    }

    if(slider == ta_max1)
    {
        if(val < sys.tank1.min)
            val = sys.tank1.min;

        sys.tank1.max = val;
        lv_slider_set_value(ta_max1, val, LV_ANIM_OFF);
    }

    // ===== TANK 2 =====
    if(slider == ta_min2)
    {
        if(val > sys.tank2.max)
            val = sys.tank2.max;

        sys.tank2.min = val;
        lv_slider_set_value(ta_min2, val, LV_ANIM_OFF);
    }

    if(slider == ta_max2)
    {
        if(val < sys.tank2.min)
            val = sys.tank2.min;

        sys.tank2.max = val;
        lv_slider_set_value(ta_max2, val, LV_ANIM_OFF);
    }

    // ===== Update label =====
    char buf[20];
    sprintf(buf, "%d%%", val);
    lv_label_set_text(label, buf);
}

void create_settings_screen()
{
    screen_settings = lv_obj_create(NULL);

    // ===== TITLE =====
    lv_obj_t *title = lv_label_create(screen_settings);
    lv_label_set_text(title, "Tank Limits");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);


    // ===== Tank 1 TITLE =====
    lv_obj_t *tank1_title = lv_label_create(screen_settings);
    lv_label_set_text(tank1_title, "Tank 1");
    lv_obj_align(tank1_title, LV_ALIGN_TOP_LEFT, 40, 30);

    // ===== Tank 2 TITLE =====
    lv_obj_t *tank2_title = lv_label_create(screen_settings);
    lv_label_set_text(tank2_title, "Tank 2");
    lv_obj_align(tank2_title, LV_ALIGN_TOP_RIGHT, -40, 30);


    // ===== TANK1 MIN =====


    val_t1_min = lv_label_create(screen_settings);

    ta_min1 = lv_slider_create(screen_settings);
    lv_obj_set_size(ta_min1, 20, 140);   // narrow + tall
    lv_obj_align(ta_min1, LV_ALIGN_LEFT_MID, 40, 0);
    lv_slider_set_range(ta_min1, 0, 100);
    lv_slider_set_value(ta_min1, sys.tank1.min, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ta_min1, lv_color_hex(0xFF0000), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ta_min1, lv_color_hex(0xFF0000), LV_PART_KNOB);

    lv_obj_add_event_cb(ta_min1, slider_event_cb, LV_EVENT_VALUE_CHANGED, val_t1_min);
    lv_obj_align_to(val_t1_min, ta_min1, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);

    // ===== TANK1 MAX =====



    val_t1_max = lv_label_create(screen_settings);


    ta_max1 = lv_slider_create(screen_settings);
    lv_obj_set_size(ta_max1, 20, 140);   // narrow + tall
    lv_obj_align(ta_max1, LV_ALIGN_LEFT_MID, 80, 0);
    lv_slider_set_range(ta_max1, 0, 100);
    lv_slider_set_value(ta_max1, sys.tank1.max, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ta_max1, lv_color_hex(0x00FF00), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ta_max1, lv_color_hex(0x00FF00), LV_PART_KNOB);

    lv_obj_add_event_cb(ta_max1, slider_event_cb, LV_EVENT_VALUE_CHANGED, val_t1_max);
    lv_obj_align_to(val_t1_max, ta_max1, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);

    // ===== TANK2 MIN =====



    val_t2_min = lv_label_create(screen_settings);


    ta_min2 = lv_slider_create(screen_settings);
    lv_obj_set_size(ta_min2, 20, 140);
    lv_obj_align(ta_min2, LV_ALIGN_RIGHT_MID, -80, 0);
    lv_slider_set_range(ta_min2, 0, 100);
    lv_slider_set_value(ta_min2, sys.tank2.min, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ta_min2, lv_color_hex(0xFF0000), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ta_min2, lv_color_hex(0xFF0000), LV_PART_KNOB);

    lv_obj_add_event_cb(ta_min2, slider_event_cb, LV_EVENT_VALUE_CHANGED, val_t2_min);
    lv_obj_align_to(val_t2_min, ta_min2, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);

    // ===== TANK2 MAX =====



    val_t2_max = lv_label_create(screen_settings);


    ta_max2 = lv_slider_create(screen_settings);
    lv_obj_set_size(ta_max2, 20, 140);
    lv_obj_align(ta_max2, LV_ALIGN_RIGHT_MID, -40, 0);
    lv_slider_set_range(ta_max2, 0, 100);
    lv_slider_set_value(ta_max2, sys.tank2.max, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ta_max2, lv_color_hex(0x00FF00), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ta_max2, lv_color_hex(0x00FF00), LV_PART_KNOB);

    lv_obj_add_event_cb(ta_max2, slider_event_cb, LV_EVENT_VALUE_CHANGED, val_t2_max);
    lv_obj_set_style_bg_color(ta_max2, lv_color_hex(0x00FF00), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(ta_max2, lv_color_hex(0x00FF00), LV_PART_KNOB);
    lv_obj_align_to(val_t2_max, ta_max2, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);



    // ===== INITIALIZE LABEL VALUES (THIS FIXES YOUR BUG) =====
    char buf[20];

    sprintf(buf, "%d%%", sys.tank1.min);
    lv_label_set_text(val_t1_min, buf);

    sprintf(buf, "%d%%", sys.tank1.max);
    lv_label_set_text(val_t1_max, buf);

    sprintf(buf, "%d%%", sys.tank2.min);
    lv_label_set_text(val_t2_min, buf);

    sprintf(buf, "%d%%", sys.tank2.max);
    lv_label_set_text(val_t2_max, buf);

    // ===== BACK BUTTON =====
    lv_obj_t *btn_back = lv_btn_create(screen_settings);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_label_set_text(lv_label_create(btn_back), "Back");

    lv_obj_add_event_cb(btn_back, goto_status, LV_EVENT_CLICKED, NULL);


}


void ops_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target(e);
    bool state = lv_obj_has_state(sw, LV_STATE_CHECKED);

    // ===== EMPTY TANK 1 =====
    if(sw == sw_empty1)
    {
        sys.tank1.empty_cmd = state;

        if(state)
            sys.tank1.auto_enabled = false;
    }

    // ===== EMPTY TANK 2 =====
    if(sw == sw_empty2)
    {
        sys.tank2.empty_cmd = state;

        if(state)
            sys.tank2.auto_enabled = false;
    }

    // ===== AUTO TANK 1 =====
    if(sw == sw_auto1)
    {
        sys.tank1.auto_enabled = state;

        // If enabling auto → cancel empty
        if(state)
            sys.tank1.empty_cmd = false;
    }

    // ===== AUTO TANK 2 =====
    if(sw == sw_auto2)
    {
        sys.tank2.auto_enabled = state;

        if(state)
            sys.tank2.empty_cmd = false;
    }
}




void create_ops_screen()
{
    screen_ops = lv_obj_create(NULL);

    lv_obj_t *title = lv_label_create(screen_ops);
    lv_label_set_text(title, "Operations");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);

    // ===== Empty Tank 1 =====
    lv_label_set_text(lv_label_create(screen_ops), "Empty Tank 1");
    lv_obj_align(lv_obj_get_child(screen_ops, -1), LV_ALIGN_TOP_LEFT, 10, 40);

    sw_empty1 = lv_switch_create(screen_ops);
    lv_obj_align(sw_empty1, LV_ALIGN_TOP_RIGHT, -10, 40);
    lv_obj_add_event_cb(sw_empty1, ops_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ===== Empty Tank 2 =====
    lv_label_set_text(lv_label_create(screen_ops), "Empty Tank 2");
    lv_obj_align(lv_obj_get_child(screen_ops, -1), LV_ALIGN_TOP_LEFT, 10, 80);

    sw_empty2 = lv_switch_create(screen_ops);
    lv_obj_align(sw_empty2, LV_ALIGN_TOP_RIGHT, -10, 80);
    lv_obj_add_event_cb(sw_empty2, ops_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ===== Auto Tank 1 =====
    lv_label_set_text(lv_label_create(screen_ops), "Automation Tank 1");
    lv_obj_align(lv_obj_get_child(screen_ops, -1), LV_ALIGN_TOP_LEFT, 10, 120);

    sw_auto1 = lv_switch_create(screen_ops);
    lv_obj_align(sw_auto1, LV_ALIGN_TOP_RIGHT, -10, 120);
    lv_obj_add_event_cb(sw_auto1, ops_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ===== Auto Tank 2 =====
    lv_label_set_text(lv_label_create(screen_ops), "Automation Tank 2");
    lv_obj_align(lv_obj_get_child(screen_ops, -1), LV_ALIGN_TOP_LEFT, 10, 160);

    sw_auto2 = lv_switch_create(screen_ops);
    lv_obj_align(sw_auto2, LV_ALIGN_TOP_RIGHT, -10, 160);
    lv_obj_add_event_cb(sw_auto2, ops_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ===== Back =====
    lv_obj_t *btn_back = lv_btn_create(screen_ops);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_label_set_text(lv_label_create(btn_back), "Back");
    lv_obj_add_event_cb(btn_back, goto_status, LV_EVENT_CLICKED, NULL);

    // ===== GLOBAL AUTOMATION =====
    lv_label_set_text(lv_label_create(screen_ops), "Global Auto");
    lv_obj_align(lv_obj_get_child(screen_ops, -1), LV_ALIGN_TOP_LEFT, 10, 200);

    sw_global_auto = lv_switch_create(screen_ops);
    lv_obj_align(sw_global_auto, LV_ALIGN_TOP_RIGHT, -10, 200);
    lv_obj_add_event_cb(sw_global_auto, global_auto_cb, LV_EVENT_VALUE_CHANGED, NULL);
}


uint16_t touch_read(uint8_t cmd)
{
    uint8_t tx[3];
    uint8_t rx[3];

    tx[0] = cmd;
    tx[1] = 0x00;
    tx[2] = 0x00;

    TOUCH_CS_LOW();
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 3, 10);
    TOUCH_CS_HIGH();

    return ((rx[1] << 8) | rx[2]) >> 3;
}

uint16_t touch_read_x()
{
    return touch_read(0x90); // X
}

uint16_t touch_read_y()
{
    return touch_read(0xD0); // Y
}

bool touch_pressed()
{
    return HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_RESET;
}

int map_touch_x(int raw)
{
    return (raw - calib.x_max) * 320 / (calib.x_min - calib.x_max);
}

int map_touch_y(int raw)
{
    return (raw - calib.y_min) * 240 / (calib.y_max - calib.y_min);
}

void get_touch(int *x, int *y)
{
    uint16_t raw_x = touch_read_x();
    uint16_t raw_y = touch_read_y();

    *x = map_touch_x(raw_x);
    *y = map_touch_y(raw_y);
}

void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static int last_x = 0, last_y = 0;

    if(touch_pressed())
    {
        get_touch(&last_x, &last_y);

        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = last_x;
        data->point.y = last_y;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void update_pump_ui()
{
    if(sys.pump1_on)
    {
        lv_led_on(pump1_led);
        lv_label_set_text(pump1_label, "Pump1: ON");
    }
    else
    {
        lv_led_off(pump1_led);
        lv_label_set_text(pump1_label, "Pump1: OFF");
    }

    if(sys.pump2_on)
    {
        lv_led_on(pump2_led);
        lv_label_set_text(pump2_label, "Pump2: ON");
    }
    else
    {
        lv_led_off(pump2_led);
        lv_label_set_text(pump2_label, "Pump2: OFF");
    }

    // ===== SOLENOID 1 =====
    if(sys.solenoid1_on)
    {
        lv_led_on(sol1_led);
        lv_label_set_text(sol1_label, "Sol1: ON");
    }
    else
    {
        lv_led_off(sol1_led);
        lv_label_set_text(sol1_label, "Sol1: OFF");
    }

    // ===== SOLENOID 2 =====
    if(sys.solenoid2_on)
    {
        lv_led_on(sol2_led);
        lv_label_set_text(sol2_label, "Sol2: ON");
    }
    else
    {
        lv_led_off(sol2_led);
        lv_label_set_text(sol2_label, "Sol2: OFF");
    }
}

void sync_ops_ui()
{
    // Tank1 Empty
    if(sys_display.tank1.empty_cmd != sys.tank1.empty_cmd)
    {
        if(sys.tank1.empty_cmd)
            lv_obj_add_state(sw_empty1, LV_STATE_CHECKED);
        else
            lv_obj_clear_state(sw_empty1, LV_STATE_CHECKED);
    }

    // Tank2 Empty
    if(sys_display.tank2.empty_cmd != sys.tank2.empty_cmd)
    {
        if(sys.tank2.empty_cmd)
            lv_obj_add_state(sw_empty2, LV_STATE_CHECKED);
        else
            lv_obj_clear_state(sw_empty2, LV_STATE_CHECKED);
    }

    // Tank1 Auto
    if(sys_display.tank1.auto_enabled != sys.tank1.auto_enabled)
    {
        if(sys.tank1.auto_enabled)
            lv_obj_add_state(sw_auto1, LV_STATE_CHECKED);
        else
            lv_obj_clear_state(sw_auto1, LV_STATE_CHECKED);
    }

    // Tank2 Auto
    if(sys_display.tank2.auto_enabled != sys.tank2.auto_enabled)
    {
        if(sys.tank2.auto_enabled)
            lv_obj_add_state(sw_auto2, LV_STATE_CHECKED);
        else
            lv_obj_clear_state(sw_auto2, LV_STATE_CHECKED);
    }

    if(sys_display.system_auto_enabled != sys.system_auto_enabled)
    {
        if(sys.system_auto_enabled)
            lv_obj_add_state(sw_global_auto, LV_STATE_CHECKED);
        else
            lv_obj_clear_state(sw_global_auto, LV_STATE_CHECKED);
    }
    // Copy current → display
    sys_display = sys;
}

void sync_settings_ui()
{
    // ===== TANK 1 MIN =====
    if(sys_display.tank1.min != sys.tank1.min)
    {
        lv_slider_set_value(ta_min1, sys.tank1.min, LV_ANIM_OFF);
    }

    // ===== TANK 1 MAX =====
    if(sys_display.tank1.max != sys.tank1.max)
    {
        lv_slider_set_value(ta_max1, sys.tank1.max, LV_ANIM_OFF);
    }

    // ===== TANK 2 MIN =====
    if(sys_display.tank2.min != sys.tank2.min)
    {
        lv_slider_set_value(ta_min2, sys.tank2.min, LV_ANIM_OFF);
    }

    // ===== TANK 2 MAX =====
    if(sys_display.tank2.max != sys.tank2.max)
    {
        lv_slider_set_value(ta_max2, sys.tank2.max, LV_ANIM_OFF);
    }
    char buf[20];

    sprintf(buf, "%d%%", sys.tank1.min);
    lv_label_set_text(val_t1_min, buf);

    sprintf(buf, "%d%%", sys.tank1.max);
    lv_label_set_text(val_t1_max, buf);

    sprintf(buf, "%d%%", sys.tank2.min);
    lv_label_set_text(val_t2_min, buf);

    sprintf(buf, "%d%%", sys.tank2.max);
    lv_label_set_text(val_t2_max, buf);
}

void update_actuators(void)
{
    // ===== PUMP 1 (PC8) =====
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8,
        sys.pump1_on ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // ===== PUMP 2 (PC9) =====
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9,
        sys.pump2_on ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // ===== SOLENOID 1 (PC10) =====
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10,
        sys.solenoid1_on ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // ===== SOLENOID 2 (PC11) =====
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11,
        sys.solenoid2_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void parse_app_command(char *cmd)
{
    // Remove garbage (just in case)
    if(strlen(cmd) == 0) return;

    // ===== DEBUG (optional) =====
    // printf("RX: %s\n", cmd);

    // ===== TANK 1 =====
    if(strcmp(cmd, "CMD:P1=1") == 0) sys.pump1_on = 1;
    else if(strcmp(cmd, "CMD:P1=0") == 0) sys.pump1_on = 0;

    else if(strcmp(cmd, "CMD:A1=1") == 0) sys.tank1.auto_enabled = 1;
    else if(strcmp(cmd, "CMD:A1=0") == 0) sys.tank1.auto_enabled = 0;

    else if(strcmp(cmd, "CMD:E1=1") == 0)
    {
        sys.tank1.empty_cmd = 1;
        sys.pump1_on = 0;
        sys.tank1.auto_enabled = 0;
    }
    else if(strcmp(cmd, "CMD:E1=0") == 0)
    {
        sys.tank1.empty_cmd = 0;
    }

    // ===== TANK 2 =====
    else if(strcmp(cmd, "CMD:P2=1") == 0) sys.pump2_on = 1;
    else if(strcmp(cmd, "CMD:P2=0") == 0) sys.pump2_on = 0;

    else if(strcmp(cmd, "CMD:A2=1") == 0) sys.tank2.auto_enabled = 1;
    else if(strcmp(cmd, "CMD:A2=0") == 0) sys.tank2.auto_enabled = 0;

    else if(strcmp(cmd, "CMD:E2=1") == 0)
    {
        sys.tank2.empty_cmd = 1;
        sys.pump2_on = 0;
        sys.tank2.auto_enabled = 0;
    }
    else if(strcmp(cmd, "CMD:E2=0") == 0)
    {
        sys.tank2.empty_cmd = 0;
    }

    // ===== SETTINGS =====
    else if(strncmp(cmd, "SET:MN1=", 8) == 0)
        sys.tank1.min = atoi(&cmd[8]);

    else if(strncmp(cmd, "SET:MX1=", 8) == 0)
        sys.tank1.max = atoi(&cmd[8]);

    else if(strncmp(cmd, "SET:MN2=", 8) == 0)
        sys.tank2.min = atoi(&cmd[8]);

    else if(strncmp(cmd, "SET:MX2=", 8) == 0)
        sys.tank2.max = atoi(&cmd[8]);
}

char tx_buf[128];

void send_system_state(void)
{
    char tx_buf[128];

    int len = sprintf(tx_buf,
    	    "L1=%d,MN1=%d,MX1=%d,A1=%d,E1=%d,"
    	    "L2=%d,MN2=%d,MX2=%d,A2=%d,E2=%d,"
    	    "P1=%d,P2=%d\n",
    	    sys.tank1.level,
    	    sys.tank1.min,
    	    sys.tank1.max,
    	    sys.tank1.auto_enabled,
    	    sys.tank1.empty_cmd,

    	    sys.tank2.level,
    	    sys.tank2.min,
    	    sys.tank2.max,
    	    sys.tank2.auto_enabled,
    	    sys.tank2.empty_cmd,

    	    sys.pump1_on,
    	    sys.pump2_on
    	);

    HAL_UART_Transmit(&huart1, (uint8_t*)tx_buf, len, 100);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

	calib.x_min = 424;
	calib.x_max = 3686;

	calib.y_min = 476;
	calib.y_max = 3653;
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
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  MX_USART6_UART_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
	LCD_Init();
	LCD_WriteCommand(0x29);
	LCD_FillScreen(BLACK);


	lv_init();

	static lv_disp_draw_buf_t draw_buf;
	static lv_color_t buf[240 * 20];

	lv_disp_draw_buf_init(&draw_buf, buf, NULL, 240 * 20);

	static lv_disp_drv_t disp_drv;
	lv_disp_drv_init(&disp_drv);

	disp_drv.hor_res = 320;
	disp_drv.ver_res = 240;
	disp_drv.flush_cb = my_flush_cb;
	disp_drv.draw_buf = &draw_buf;

	lv_disp_drv_register(&disp_drv);
//	run_touch_calibration();
	create_status_screen();
	create_settings_screen();
	create_ops_screen();

	lv_scr_load(screen_status);
	HAL_UART_Receive_IT(&huart2, &rx_byte1, 1);
	HAL_UART_Receive_IT(&huart6, &rx_byte2, 1);
	HAL_UART_Receive_IT(&huart1, &rx_byte_app, 1);

//		char calib_buf[100];
//
//		sprintf(calib_buf, "Xmin:%d Xmax:%d\nYmin:%d Ymax:%d",
//		        calib.x_min, calib.x_max,
//		        calib.y_min, calib.y_max);
//
//
//
//		/* OPTIONAL: print once */
//		sprintf(calib_buf, "X:%d-%d Y:%d-%d",
//		        calib.x_min, calib.x_max,
//		        calib.y_min, calib.y_max);
//
//		lv_obj_t *label = lv_label_create(lv_scr_act());
//		lv_label_set_text(label, calib_buf);
//		lv_obj_center(label);
//
//		lv_timer_handler();
//		HAL_Delay(2000);

//		/* CLEAN ONCE */
//		lv_obj_clean(lv_scr_act());

		/* CREATE UI ONCE */
//		create_status_screen();
//		create_settings_screen();
//		create_ops_screen();
//
//		lv_scr_load(screen_status);


//	while(1)
//	{
//		if(touch_pressed())
//		{
//		    if(HAL_GetTick() - last_touch_time > 50)
//		    {
//		        last_touch_time = HAL_GetTick();
//
//		        uint16_t x = touch_read_x();
//		        uint16_t y = touch_read_y();
//
//		        char buf[50];
//		        sprintf(buf, "X:%d Y:%d", x, y);
//
//		        lv_label_set_text(label, buf);
//		    }
//		}
//
//	    lv_timer_handler();
//	    HAL_Delay(5);
//	}


	lv_indev_drv_t indev_drv;
	lv_indev_drv_init(&indev_drv);

	indev_drv.type = LV_INDEV_TYPE_POINTER;
	indev_drv.read_cb = touch_read_cb;

	lv_indev_drv_register(&indev_drv);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  lv_timer_handler();
	      HAL_Delay(5);
	      if(HAL_GetTick() - last_tx > 1000)
	      {
	          last_tx = HAL_GetTick();
	          send_system_state();
	      }
	      // simulate sensor
//	      sys.tank1.level += rand()%3 - 1;
//	      sys.tank2.level += rand()%3 - 1;

	      lv_bar_set_value(bar1, sys.tank1.level, LV_ANIM_ON);
	      lv_bar_set_value(bar2, sys.tank2.level, LV_ANIM_ON);

	      lv_obj_set_style_bg_color(bar1, get_level_color(sys.tank1.level), LV_PART_INDICATOR);
	      lv_obj_set_style_bg_color(bar2, get_level_color(sys.tank2.level), LV_PART_INDICATOR);

//	      sys.pump1_on = (sys.tank1_level < sys.tank1.min);
//	      sys.pump2_on = (sys.tank2_level < sys.tank2.min);
//
	      char buf[32];
	      sprintf(buf, "Tank1: %d%%", sys.tank1.level);
	      lv_label_set_text(label_t1, buf);

	      sprintf(buf, "Tank2: %d%%", sys.tank2.level);
	      lv_label_set_text(label_t2, buf);
//
//	      if(sys.pump1_on) lv_led_on(pump1_led);
//	      else lv_led_off(pump1_led);
//
//	      if(sys.pump2_on) lv_led_on(pump2_led);
//	      else lv_led_off(pump2_led);
	      // ===== TANK 1 =====
	      if(sys.system_auto_enabled && sys.tank1.auto_enabled && !sys.tank1.empty_cmd)
	      {
	          if(sys.tank1.level < sys.tank1.min)
	              sys.pump1_on = true;
	          else if(sys.tank1.level > sys.tank1.max)
	              sys.pump1_on = false;
	      }
	      else
	      {
	          sys.pump1_on = false;
	      }

	      // ===== TANK 2 =====
	      if(sys.system_auto_enabled && sys.tank2.auto_enabled && !sys.tank2.empty_cmd)
	      {
	          if(sys.tank2.level < sys.tank2.min)
	              sys.pump2_on = true;
	          else if(sys.tank2.level > sys.tank2.max)
	              sys.pump2_on = false;
	      }
	      else
	      {
	          sys.pump2_on = false;
	      }

	      // ===== TANK 1 =====
	      if(sys.tank1.empty_cmd)
	      {
	          // Manual override
	          sys.solenoid1_on = true;
	          sys.pump1_on = false;
	      }
	      else if(sys.system_auto_enabled && sys.tank1.auto_enabled)
	      {
	          sys.solenoid1_on = false;

	          if(sys.tank1.level < sys.tank1.min)
	              sys.pump1_on = true;
	          else if(sys.tank1.level > sys.tank1.max)
	              sys.pump1_on = false;
	      }
	      else
	      {
	          sys.pump1_on = false;
	          sys.solenoid1_on = false;
	      }


	      // ===== TANK 2 =====
	      if(sys.tank2.empty_cmd)
	      {
	          sys.solenoid2_on = true;
	          sys.pump2_on = false;
	      }
	      else if(sys.system_auto_enabled && sys.tank2.auto_enabled)
	      {
	          sys.solenoid2_on = false;

	          if(sys.tank2.level < sys.tank2.min)
	              sys.pump2_on = true;
	          else if(sys.tank2.level > sys.tank2.max)
	              sys.pump2_on = false;
	      }
	      else
	      {
	          sys.pump2_on = false;
	          sys.solenoid2_on = false;
	      }
	      update_actuators();
	      update_pump_ui();
	      sync_settings_ui();
	      sync_ops_ui();
//	  LCD_WriteBus(0xFFFF);
//	  HAL_Delay(500); // ALL 1s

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  * @brief USART6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART6_UART_Init(void)
{

  /* USER CODE BEGIN USART6_Init 0 */

  /* USER CODE END USART6_Init 0 */

  /* USER CODE BEGIN USART6_Init 1 */

  /* USER CODE END USART6_Init 1 */
  huart6.Instance = USART6;
  huart6.Init.BaudRate = 9600;
  huart6.Init.WordLength = UART_WORDLENGTH_8B;
  huart6.Init.StopBits = UART_STOPBITS_1;
  huart6.Init.Parity = UART_PARITY_NONE;
  huart6.Init.Mode = UART_MODE_TX_RX;
  huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart6.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART6_Init 2 */

  /* USER CODE END USART6_Init 2 */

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
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13
                          |GPIO_PIN_14|GPIO_PIN_15|GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|LD3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_0, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_1|USB_PowerSwitchOn_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);

  /*Configure GPIO pins : PE2 PE3 PE4 PE5
                           PE6 PE7 PE8 PE9
                           PE10 PE11 PE12 PE13
                           PE14 PE15 PE0 PE1 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13
                          |GPIO_PIN_14|GPIO_PIN_15|GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : USER_Btn_Pin */
  GPIO_InitStruct.Pin = USER_Btn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USER_Btn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : RMII_MDC_Pin RMII_RXD0_Pin RMII_RXD1_Pin */
  GPIO_InitStruct.Pin = RMII_MDC_Pin|RMII_RXD0_Pin|RMII_RXD1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : RMII_REF_CLK_Pin RMII_MDIO_Pin RMII_CRS_DV_Pin */
  GPIO_InitStruct.Pin = RMII_REF_CLK_Pin|RMII_MDIO_Pin|RMII_CRS_DV_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LD1_Pin LD3_Pin PB8 */
  GPIO_InitStruct.Pin = LD1_Pin|LD3_Pin|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PG0 PG1 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : RMII_TXD1_Pin */
  GPIO_InitStruct.Pin = RMII_TXD1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
  HAL_GPIO_Init(RMII_TXD1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : STLK_RX_Pin STLK_TX_Pin */
  GPIO_InitStruct.Pin = STLK_RX_Pin|STLK_TX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART3;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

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

  /*Configure GPIO pins : PC8 PC9 PC10 PC11 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_VBUS_Pin */
  GPIO_InitStruct.Pin = USB_VBUS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USB_VBUS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : USB_ID_Pin USB_DM_Pin USB_DP_Pin */
  GPIO_InitStruct.Pin = USB_ID_Pin|USB_DM_Pin|USB_DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF10_OTG_FS;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PD1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : RMII_TX_EN_Pin RMII_TXD0_Pin */
  GPIO_InitStruct.Pin = RMII_TX_EN_Pin|RMII_TXD0_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART1)
	{
	    if(rx_byte_app == '\n')
	    {
	        rx_buf_app[rx_index_app] = '\0';

	        parse_app_command(rx_buf_app);

	        rx_index_app = 0;
	    }
	    else if(rx_byte_app != '\r')
	    {
	        if(rx_index_app < 63)
	            rx_buf_app[rx_index_app++] = rx_byte_app;
	        else
	            rx_index_app = 0;
	    }

	    HAL_UART_Receive_IT(&huart1, &rx_byte_app, 1);
	}
    // ===== USART2 → Tank 1 =====
    if(huart->Instance == USART2)
    {
        if(rx_byte1 == '\n')
        {
            rx_buf1[rx_index1] = '\0';

            int level = atoi(rx_buf1);
            if(level >= 0 && level <= 100)
            {
                sys.tank1.level = level;
            }

            rx_index1 = 0;
        }
        else if(rx_byte1 != '\r')
        {
            if(rx_index1 < RX_BUF_SIZE - 1)
                rx_buf1[rx_index1++] = rx_byte1;
            else
                rx_index1 = 0;
        }

        HAL_UART_Receive_IT(&huart2, &rx_byte1, 1);
    }

    // ===== USART6 → Tank 2 =====
    if(huart->Instance == USART6)
    {
        if(rx_byte2 == '\n')
        {
            rx_buf2[rx_index2] = '\0';

            int level = atoi(rx_buf2);
            if(level >= 0 && level <= 100)
            {
                sys.tank2.level = level;
            }

            rx_index2 = 0;
        }
        else if(rx_byte2 != '\r')
        {
            if(rx_index2 < RX_BUF_SIZE - 1)
                rx_buf2[rx_index2++] = rx_byte2;
            else
                rx_index2 = 0;
        }

        HAL_UART_Receive_IT(&huart6, &rx_byte2, 1);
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
