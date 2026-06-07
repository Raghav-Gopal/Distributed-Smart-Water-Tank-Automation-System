/*
 * keypad.c
 *
 *  Created on: Mar 28, 2026
 *      Author: MANGALSING THAKARE
 */


#include "keypad.h"

// Row pins
uint16_t row_pins[4] = {
    GPIO_PIN_3,   // PA3
    GPIO_PIN_1,   // PB1
    GPIO_PIN_11,  // PF11
    GPIO_PIN_12   // PF12
};

GPIO_TypeDef* row_ports[4] = {
    GPIOA,
    GPIOB,
    GPIOF,
    GPIOF
};

// Column pins (all on GPIOA)
uint16_t col_pins[3] = {
    GPIO_PIN_4,
    GPIO_PIN_5,
    GPIO_PIN_6
};

GPIO_TypeDef* col_port = GPIOA;

// Key map
char key_map[4][3] = {
    {'#','0','*'},
    {'9','8','7'},
    {'6','5','4'},
    {'3','2','1'}
};

char keypad_read(void)
{
    // Scan rows
    for(int i = 0; i < 4; i++)
    {
        // Set all rows HIGH
        for(int r = 0; r < 4; r++)
        {
            HAL_GPIO_WritePin(row_ports[r], row_pins[r], GPIO_PIN_SET);
        }

        // Set current row LOW
        HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_RESET);

        // Read columns
        for(int j = 0; j < 3; j++)
        {
            if(HAL_GPIO_ReadPin(col_port, col_pins[j]) == GPIO_PIN_RESET)
            {
                HAL_Delay(150); // debounce

                // wait until key released
                while(HAL_GPIO_ReadPin(col_port, col_pins[j]) == GPIO_PIN_RESET);

                return key_map[i][j];
            }
        }
    }

    return 0; // no key pressed
}
