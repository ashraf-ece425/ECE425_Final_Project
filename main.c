/**
 * @file main.c
 *
 * @brief Main source code for the Smart Door Lock Program.
 *
 * This file contains the main entry point and function definitions for the Smart Door Lock program.
 * It interfaces with the Servo Motor, KeyPad, and RGB LED of the Tiva C Series TM4C123G LaunchPad.
 * The lock/unlock position of the Servo motor is determined by this code, and the RGB LED will be
 * used to indicate whether the motor is in a locked or unlocked position.
 *
 * To verify the pinout of the user LED, refer to the Tiva C Series TM4C123G LaunchPad User's Guide
 * Link: https://www.ti.com/lit/pdf/spmu296
 *
 * @author Ashraf Abdelgawad
 */
 
#include "TM4C123GH6PM.h"
#include "SysTick_Delay.h"
#include "PWM0_0.h"
#include "PMOD_ENC.h"
#include "EduBase_LCD.h"
#include "Timer_0A_Interrupt.h"
#include "GPIO.h"
#include <string.h>
#include <stdio.h>

#define SERVO_PERIOD    40000 // 20ms at 2MHz PWM clock (default)
#define LOCK_POSITION		2000 	// 1ms pulse
#define UNLOCK_POSITION	4000	// 2ms pulse

#define MAX_COUNT 15

static uint8_t state = 0;
static uint8_t last_state = 0;
static uint8_t pmod_enc_btn_pressed = 0;
static int prev_main_menu_counter = 0xFF;
static int main_menu_counter = 0;
static uint8_t position = 0;
static int8_t direction = 0;
static uint8_t current_digit = 0;
static uint8_t entered_code[4] = {0};
static const uint8_t correct_code[4] = {3, 5, 1, 9};

void PMOD_ENC_Task(void);
void Display_Main_Menu(int main_menu_state);
void Process_Main_Menu_Selection(void);

int main(void)
{
	SysTick_Delay_Init();
	EduBase_LCD_Init();
	PMOD_ENC_Init();
	RGB_LED_Init();
	Timer_0A_Interrupt_Init(&PMOD_ENC_Task);
	
	PWM0_0_Init(SERVO_PERIOD, LOCK_POSITION);
	RGB_LED_Output(RGB_LED_RED);
	
	// uint8_t entered_code[4] = {0};
	// uint8_t position = 0;
	// int8_t direction = 0;
	// uint8_t current_digit = 0;
	
	last_state = PMOD_ENC_Get_State();
	// EduBase_LCD_Enable_Display();

	while(1)
	{
		if (prev_main_menu_counter != main_menu_counter)
		{
			EduBase_LCD_Clear_Display();
			Display_Main_Menu(main_menu_counter);
			prev_main_menu_counter = main_menu_counter;
		}
		
		Process_Main_Menu_Selection();
		EduBase_LCD_Set_Cursor(0, 0);
		SysTick_Delay1ms(100);
		
		
		state = PMOD_ENC_Get_State();
		direction = PMOD_ENC_Get_Rotation(state, last_state);
		last_state = state;
		/*
		// ROTATION DETECTION
		// Rotate to select digit 0–9
		if (direction == 1)
		{
			if (current_digit < 9)
			{
				current_digit++;
				EduBase_LCD_Set_Cursor(position, 1);
				EduBase_LCD_Send_Data('0' + current_digit);
			}
		}
		else if (direction == -1)
		{
			if (current_digit > 0)
			{
				current_digit--;
				EduBase_LCD_Set_Cursor(position, 1);
				EduBase_LCD_Send_Data('0' + current_digit);
			}
		}

		// Button press to confirm digit
		if (PMOD_ENC_Button_Read(state))
		{
			SysTick_Delay1ms(150); // debounce
			entered_code[position] = current_digit;
			position++;
			
			while(PMOD_ENC_Button_Read(PMOD_ENC_Get_State())); // wait release

			if (position >= 4)
			{
				// Check password
				uint8_t match = 1;
				for (int i = 0; i < 4; i++)
				{
					if (entered_code[i] != correct_code[i])
					{
						match = 0;
					}
				}

				EduBase_LCD_Clear_Display();
				EduBase_LCD_Set_Cursor(0,0);

				if (match)
				{
					RGB_LED_Output(RGB_LED_GREEN);
					PWM0_0_Update_Duty_Cycle(UNLOCK_POSITION);
					EduBase_LCD_Display_String("UNLOCKED");
				}
				else
				{
					RGB_LED_Output(RGB_LED_RED);
					PWM0_0_Update_Duty_Cycle(LOCK_POSITION);
					EduBase_LCD_Display_String("LOCKED");
				}

				SysTick_Delay1ms(2000);

				// Reset screen
				position = 0;
				current_digit = 0;

				EduBase_LCD_Clear_Display();
				EduBase_LCD_Set_Cursor(0, 0);
				EduBase_LCD_Display_String("Enter Code:");
				EduBase_LCD_Set_Cursor(0, 1);
				EduBase_LCD_Send_Data('0');
				EduBase_LCD_Send_Command(0x0F); // Cursor ON + Blink ON
			}
			else
			{
				current_digit = 0;
				EduBase_LCD_Set_Cursor(position, 1);
				EduBase_LCD_Send_Data('0');
				EduBase_LCD_Send_Command(0x0F);
			}

			// Wait until button released
			// while (PMOD_ENC_Button_Read(PMOD_ENC_Get_State()));
		}*/
	}
}


void PMOD_ENC_Task(void)
{
	state = PMOD_ENC_Get_State();

	if (PMOD_ENC_Button_Read(state) && !PMOD_ENC_Button_Read(last_state))
	{
			pmod_enc_btn_pressed = 1;
	}

	if (main_menu_counter < 0)
	{
			main_menu_counter = 0;
	}
	else if (main_menu_counter > MAX_COUNT)
	{
			main_menu_counter = MAX_COUNT;
	}
	else
	{
			main_menu_counter = main_menu_counter + PMOD_ENC_Get_Rotation(state, last_state);
	}

	last_state = state;
}


void Display_Main_Menu(int main_menu_state)
{
	switch (main_menu_state)
	{
		case 0x00:
		{
			EduBase_LCD_Set_Cursor(0, 0);
			// SysTick_Delay1ms(100);
			EduBase_LCD_Send_Data(0x03);
			EduBase_LCD_Display_String("Enter Code:");
			EduBase_LCD_Set_Cursor(0, 1);
			EduBase_LCD_Send_Data('0');
			EduBase_LCD_Send_Command(0x0F); // Cursor ON + Blink ON
			break;
		}

		/*case 0x01:
		{
			EduBase_LCD_Set_Cursor(0, 1);
			EduBase_LCD_Send_Data(0x03);
			EduBase_LCD_Set_Cursor(1, 0);
			EduBase_LCD_Display_String("TURN OFF LEDS");
			EduBase_LCD_Set_Cursor(1, 1);
			EduBase_LCD_Display_String("TURN ON LEDS");
			break;
		}*/
	}
}

void Process_Main_Menu_Selection(void)
{
	if (pmod_enc_btn_pressed == 1)
	{
		pmod_enc_btn_pressed = 0;
		prev_main_menu_counter = 0xFF;

		switch (main_menu_counter)
		{
			case 0x00:
			{
				
				
				// EduBase_LCD_Display_String("CASE 0");
				break;
			}

			case 0x01:
			{
				
				
				EduBase_LCD_Display_String("CASE 1");
				break;
			}
		}
	}
}