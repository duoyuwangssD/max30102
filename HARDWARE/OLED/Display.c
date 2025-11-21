#include "Include.h"
//extern float  voltage_0,Buck,Boost,Battary,Battary_A;
//extern u16 ADC_Batter_1,ADC_Batter_2,ADC_Batter_3,ADC_Batter_4,ADC_Batter_5,ADC_Batter_6;
void Display_Connect_B(void)
{
	OLED_ShowCHinese(0,0,0);  																																									 /*电量*/
	OLED_ShowCHinese(16,0,1);
	OLED_ShowCHinese(32,0,2);
	
	OLED_ShowCHinese(0,3,3);  																																									 /*状态*/
	OLED_ShowCHinese(16,3,4);
	OLED_ShowCHinese(32,3,2);
	
	OLED_ShowCHinese(0,6,5);																																										/*温度*/
	OLED_ShowCHinese(16,6,6);
	OLED_ShowCHinese(32,6,2);
}

void Display_normal_B(void)
{
	OLED_ShowCHinese(0,0,0);  																																								 /*电量*/
	OLED_ShowCHinese(16,0,1);
	OLED_ShowCHinese(32,0,2);
	OLED_ShowChar(56,1,'%',14);
//	if(Battary_A<0)
//	{
//		OLED_ShowNum(36,1,0,3,14);
//	}
//	else if(Battary>100)
//	{
//		OLED_ShowNum(36,1,100,3,14);
//	}
//	else
//	OLED_ShowNum(36,1,Battary,3,14);
//	
//	OLED_ShowCHinese(64,0,5);																																						   /*温度*/
//	OLED_ShowCHinese(80,0,6);
//	OLED_ShowCHinese(96,0,2);
////	temperature();
	
	OLED_ShowString(60,3,"Boost:",12);
	
	OLED_ShowCHinese(0,4,7);  			 																																		   	/*目标*/
	OLED_ShowCHinese(16,4,8);
	OLED_ShowCHinese(32,4,2);
	
//	Batter_Value_Calue();
	OLED_ShowCHinese(0,6,9);  																																					   /*当下*/
	OLED_ShowCHinese(16,6,10);
	OLED_ShowCHinese(32,6,2);

//	exchange(Boost,60,6);
//	
//	OLED_ShowString(96,6,"v",16);
}
