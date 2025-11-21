#include "max30102.h"
#include "myiic.h"
#include "delay.h"
#include <stdio.h>
u8 max30102_Bus_Write(u8 Register_Address, u8 Word_Data)
{
	IIC_Start();
	IIC_Send_Byte(max30102_WR_address | I2C_WR);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}
	IIC_Send_Byte(Register_Address);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}
	IIC_Send_Byte(Word_Data);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}
	IIC_Stop();
	return 1;

cmd_fail:
	IIC_Stop();
	return 0;
}

u8 max30102_Bus_Read(u8 Register_Address)
{
	u8 data;

	IIC_Start();
	IIC_Send_Byte(max30102_WR_address | I2C_WR);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}
	IIC_Send_Byte((uint8_t)Register_Address);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}

	IIC_Start();
	IIC_Send_Byte(max30102_WR_address | I2C_RD);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}

	data = IIC_Read_Byte(0);
	IIC_NAck();
	IIC_Stop();
	return data;

cmd_fail:
	IIC_Stop();
	return 0;
}

void max30102_FIFO_ReadBytes(u8 Register_Address, u8* Data)
{	
	u8 i = 0;
	
	// 先读取中断状态寄存器来清除中断标志
	max30102_Bus_Read(REG_INTR_STATUS_1);
	max30102_Bus_Read(REG_INTR_STATUS_2);
	
	IIC_Start();
	IIC_Send_Byte(max30102_WR_address | I2C_WR);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}
	IIC_Send_Byte((uint8_t)Register_Address);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}

	IIC_Start();
	IIC_Send_Byte(max30102_WR_address | I2C_RD);
	if (IIC_Wait_Ack() != 0) {
		goto cmd_fail;
	}

	// 读取 6 个字节数据，前 5 个字节需要 ACK，最后一个字节 NAck
	for(i = 0; i < 5; i++) {
		Data[i] = IIC_Read_Byte(1);  // 返回 ACK
	}
	Data[5] = IIC_Read_Byte(0);  // 最后一个字节返回 NAck
	
	IIC_Stop();
	return;

cmd_fail:
	IIC_Stop();
}

void max30102_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	IIC_Init();
	
	max30102_reset();
	delay_ms(100);

	// 中断配置
	max30102_Bus_Write(REG_INTR_ENABLE_1, 0xc0);
	max30102_Bus_Write(REG_INTR_ENABLE_2, 0x00);

	// FIFO 配置
	max30102_Bus_Write(REG_FIFO_WR_PTR, 0x00);
	max30102_Bus_Write(REG_OVF_COUNTER, 0x00);
	max30102_Bus_Write(REG_FIFO_RD_PTR, 0x00);
	max30102_Bus_Write(REG_FIFO_CONFIG, 0x0f);

	// 模式配置
	max30102_Bus_Write(REG_MODE_CONFIG, 0x03);

	// SPO2 配置
	max30102_Bus_Write(REG_SPO2_CONFIG, 0x27);

	// ===== 关键修复：降低 LED 功率避免饱和 =====
	// 原来: 0x55 (17mA) → 饱和
	// 改为: 0x20 (5mA) 或 0x30 (9mA) → 正常范围
	max30102_Bus_Write(REG_LED1_PA, 0x20);   // RED LED - 降低功率
	max30102_Bus_Write(REG_LED2_PA, 0x20);   // IR LED - 降低功率
	max30102_Bus_Write(REG_PILOT_PA, 0x7f);

	delay_ms(100);
	printf("MAX30102 init complete (LED Power Reduced)\n");
}

void max30102_reset(void)
{
	max30102_Bus_Write(REG_MODE_CONFIG, 0x40);
	delay_ms(50);
}

void maxim_max30102_write_reg(uint8_t uch_addr, uint8_t uch_data)
{
	IIC_Write_One_Byte(I2C_WRITE_ADDR, uch_addr, uch_data);
}

void maxim_max30102_read_reg(uint8_t uch_addr, uint8_t *puch_data)
{
	IIC_Read_One_Byte(I2C_WRITE_ADDR, uch_addr, puch_data);
}

void maxim_max30102_read_fifo(uint32_t *pun_red_led, uint32_t *pun_ir_led)
{
	uint32_t un_temp;
	unsigned char uch_temp;
	char ach_i2c_data[6];
	*pun_red_led = 0;
	*pun_ir_led = 0;

	maxim_max30102_read_reg(REG_INTR_STATUS_1, &uch_temp);
	maxim_max30102_read_reg(REG_INTR_STATUS_2, &uch_temp);
	
	IIC_ReadBytes(I2C_WRITE_ADDR, REG_FIFO_DATA, (u8 *)ach_i2c_data, 6);
	
	un_temp = (unsigned char)ach_i2c_data[0];
	un_temp <<= 8;
	*pun_red_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[1];
	un_temp <<= 8;
	*pun_red_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[2];
	*pun_red_led += un_temp;
	
	un_temp = (unsigned char)ach_i2c_data[3];
	un_temp <<= 8;
	*pun_ir_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[4];
	un_temp <<= 8;
	*pun_ir_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[5];
	*pun_ir_led += un_temp;
	
	*pun_red_led &= 0x03FFFF;
	*pun_ir_led &= 0x03FFFF;
}

