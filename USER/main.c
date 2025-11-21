/*************************************************************************************
MAX30102 Blood Oxygen & Heart Rate Monitor - Display Fixed Version
**************************************************************************************/

#include "led.h"
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "max30102.h" 
#include "myiic.h"
#include "oled.h"
#include "algorithm_by_RF.h"

#define BUFFER_SIZE (FS*ST)

uint8_t max_id;
float n_spo2, ratio, correl;
int8_t ch_spo2_valid;
int32_t n_heart_rate;
int8_t ch_hr_valid;
int32_t i;
uint8_t temp[6];
uint8_t data[3] = {0, 0, 0};

// 调试统计
uint32_t ir_min, ir_max;
uint32_t red_min, red_max;
uint32_t ir_valid_count;

// 平滑输出
int32_t last_valid_hr = 0;
float last_valid_spo2 = 0;
int32_t invalid_count = 0;

int main()
{
	uint32_t aun_ir_buffer[BUFFER_SIZE];
	uint32_t aun_red_buffer[BUFFER_SIZE];
	uint8_t uch_dummy;
	u8 str[100];
	uint32_t timeout_count;
	
	NVIC_Configuration();
	delay_init();
	uart_init(115200);
	OLED_Init();
	OLED_Clear();
	
	printf("\n========================================\n");
	printf("MAX30102 Blood Oxygen & Heart Rate Monitor\n");
	printf("========================================\n\n");
	
	// MAX30102 初始化
	max30102_reset();
	delay_ms(1000);
	maxim_max30102_read_reg(REG_INTR_STATUS_1, &uch_dummy);
	max30102_init();
	max_id = max30102_Bus_Read(REG_PART_ID);
	printf("MAX30102 ID: 0x%02X\n\n", max_id);
	
	// 清空 FIFO
	printf("Clearing FIFO...\n");
	for(i = 0; i < 5; i++) {
		while(MAX30102_INT == 1);
		max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);
		delay_ms(20);
	}
	printf("FIFO cleared, ready to collect data...\n\n");
	
	while(1)
	{
		// ========== 第1步：采集数据 ==========
		ir_min = 0xFFFFFFFF;
		ir_max = 0;
		red_min = 0xFFFFFFFF;
		red_max = 0;
		ir_valid_count = 0;
		
		for(i = 0; i < BUFFER_SIZE; i++)
		{
			// 等待中断
			timeout_count = 0;
			while(MAX30102_INT == 1 && timeout_count < 5000000) {
				timeout_count++;
			}
			
			if(timeout_count >= 5000000) {
				printf("INT timeout at sample %ld\n", i);
				break;
			}
			
			// 读取数据
			max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);
			
			aun_red_buffer[i] = ((uint32_t)(temp[0] & 0x03) << 16) | 
							    ((uint32_t)temp[1] << 8) | 
							    ((uint32_t)temp[2]);
			
			aun_ir_buffer[i] = ((uint32_t)(temp[3] & 0x03) << 16) | 
						       ((uint32_t)temp[4] << 8) | 
						       ((uint32_t)temp[5]);

			// 统计最大最小值
			if(aun_ir_buffer[i] > 0) {
				if(aun_ir_buffer[i] < ir_min) ir_min = aun_ir_buffer[i];
				if(aun_ir_buffer[i] > ir_max) ir_max = aun_ir_buffer[i];
			}
			
			if(aun_red_buffer[i] > 0) {
				if(aun_red_buffer[i] < red_min) red_min = aun_red_buffer[i];
				if(aun_red_buffer[i] > red_max) red_max = aun_red_buffer[i];
			}
			
			// 统计有效数据点
			if(aun_ir_buffer[i] > 1000) {
				ir_valid_count++;
			}
		}

		// 调试输出
		printf("Cycle Data: IR[%ld~%ld] RED[%ld~%ld] Valid:%ld/%d\n", 
			   ir_min, ir_max, red_min, red_max, ir_valid_count, BUFFER_SIZE);

		// ========== 第2步：调用算法 ==========
		rf_heart_rate_and_oxygen_saturation(aun_ir_buffer, BUFFER_SIZE, aun_red_buffer, 
											&n_spo2, &ch_spo2_valid, &n_heart_rate, 
											&ch_hr_valid, &ratio, &correl);

		// ========== 第3步：改进的有效性判定 ==========
		if(ir_max < 5000 || (ir_max - ir_min) < 1000 || ir_valid_count < (BUFFER_SIZE * 0.3)) {
			ch_hr_valid = 0;
			ch_spo2_valid = 0;
		}

		// ========== 第4步：OLED 显示（关键修复！） ==========
		// 只在显示结果时才清屏，不要在循环顶部清屏！
		
		if((ch_hr_valid == 1) && (ch_spo2_valid == 1))
		{
			// 历史值平滑
			data[0] = data[1];
			data[1] = data[2];
			data[2] = n_heart_rate;
			
			if(data[1] > 20 && data[0] > 20) {
				n_heart_rate = (data[0] + data[1] + data[2]) / 3;
			}

			last_valid_hr = n_heart_rate;
			last_valid_spo2 = n_spo2;
			invalid_count = 0;

			// 清屏一次后显示有效结果
			OLED_Clear();
			
			// 第1行：心率和血氧
			sprintf((char *)str, "HR:%3ld SpO2:%3.0f%%", n_heart_rate, n_spo2);
			OLED_ShowString(0, 0, str, 16);
			
			// 第2行：信号范围
			sprintf((char *)str, "IR:%ld-%ld", ir_min, ir_max);
			OLED_ShowString(0, 2, str, 12);
			
			// 第3行：状态
			sprintf((char *)str, "** VALID **");
			OLED_ShowString(0, 4, str, 12);
			
			printf("? Valid - HR:%ld bpm, SpO2:%.0f%%\n\n", n_heart_rate, n_spo2);
		}
		else
		{
			invalid_count++;
			
			// 显示上一次有效值（持续3个周期）
			if(last_valid_hr > 0 && invalid_count < 3) {
				OLED_Clear();
				sprintf((char *)str, "HR:%3ld SpO2:%3.0f%%", last_valid_hr, last_valid_spo2);
				OLED_ShowString(0, 0, str, 16);
			} else {
				OLED_Clear();
				sprintf((char *)str, "HR:--- SpO2:---");
				OLED_ShowString(0, 0, str, 16);
				last_valid_hr = 0;
			}
			
			// 第2行：信号范围
			sprintf((char *)str, "IR:%ld-%ld", ir_min, ir_max);
			OLED_ShowString(0, 2, str, 12);
			
			// 第3行：诊断
			if(ir_max > 200000) {
				sprintf((char *)str, "ADC Overflow!");
			}
			else if(ir_max < 5000) {
				sprintf((char *)str, "Signal weak");
			} 
			else if((ir_max - ir_min) < 1000) {
				sprintf((char *)str, "Flat wave");
			}
			else {
				sprintf((char *)str, "Detecting...");
			}
			OLED_ShowString(0, 4, str, 12);
			
			printf("? Diagnosing...\n\n");
		}

		// 关键：保持屏幕显示 1 秒以上，让肉眼看清楚
		delay_ms(1000);  // ← 改为 1000ms，确保用户能看到结果
	}
}

