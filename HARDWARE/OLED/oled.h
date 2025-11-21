#ifndef __OLED_H
#define __OLED_H			  	 
#include "sys.h"
#include "stdlib.h"	    	
#define OLED_MODE 0          // OLED工作模式
#define SIZE 8               // 默认字体大小
#define XLevelL		0x00     // 列地址低位
#define XLevelH		0x10     // 列地址高位
#define Max_Column	128     // 最大列数(分辨率)
#define Max_Row		64       // 最大行数(分辨率)
#define	Brightness	0xFF    // 亮度设置
#define X_WIDTH 	128      // X轴宽度
#define Y_WIDTH 	64       // Y轴宽度
	    						  
//-----------------OLED IIC端口定义----------------  					   
// IIC接口的GPIO引脚定义
#define OLED_SCLK_Clr() GPIO_ResetBits(GPIOC,GPIO_Pin_13)  // 时钟线置低
#define OLED_SCLK_Set() GPIO_SetBits(GPIOC,GPIO_Pin_13)    // 时钟线置高

#define OLED_SDIN_Clr() GPIO_ResetBits(GPIOC,GPIO_Pin_14)  // 数据线置低
#define OLED_SDIN_Set() GPIO_SetBits(GPIOC,GPIO_Pin_14)    // 数据线置高

#define OLED_CMD  0	 // 写命令模式
#define OLED_DATA 1	 // 写数据模式

// OLED控制用函数声明
void OLED_WR_Byte(unsigned dat,unsigned cmd);      // 向OLED写入字节
void OLED_Display_On(void);                        // 开启显示
void OLED_Display_Off(void);	                   // 关闭显示
void OLED_Init(void);                              // OLED初始化
void OLED_Clear(void);                             // 清屏
void OLED_DrawPoint(u8 x,u8 y,u8 t);               // 画点
void OLED_Fill(u8 x1,u8 y1,u8 x2,u8 y2,u8 dot);    // 区域填充
void OLED_ShowChar(u8 x,u8 y,u8 chr,u8 Char_Size); // 显示字符
void OLED_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 size); // 显示数字
void OLED_ShowString(u8 x,u8 y, u8 *p,u8 Char_Size); // 显示字符串
void OLED_Set_Pos(unsigned char x, unsigned char y); // 设置坐标
void OLED_ShowCHinese(u8 x,u8 y,u8 no);            // 显示中文
void OLED_DrawBMP(unsigned char x0, unsigned char y0,unsigned char x1, unsigned char y1,unsigned char BMP[]); // 显示BMP图片
void Delay_50ms(unsigned int Del_50ms);            // 50ms延时
void Delay_1ms(unsigned int Del_1ms);              // 1ms延时
void fill_picture(unsigned char fill_Data);        // 图片填充
void Picture(void);                                // 显示图片
void OLED_IIC_Start(void);                         // IIC起始信号
void OLED_IIC_Stop(void);                          // IIC停止信号
void Write_IIC_Command(unsigned char IIC_Command); // 写命令
void Write_IIC_Data(unsigned char IIC_Data);       // 写数据
void Write_IIC_Byte(unsigned char IIC_Byte);       // 写字节
void OLED_IIC_Wait_Ack(void);                      // 等待应答

// 自定义显示函数声明
void Display_Connect_B(void);    // 显示连接状态
void Display_normal_B(void);     // 显示正常状态

#endif  

