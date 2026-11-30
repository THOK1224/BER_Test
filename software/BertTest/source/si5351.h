/**
 *******************************************************************************
 * @file  si5351.h
 * @brief Si5351A 时钟发生器驱动：4 路 N×64k 输出（CLK0~CLK3）
 * 说明: 依赖 drv_iic 的 I2C 主机接口；输出与模块 TXC 一一对应
 *       （原理图 CLK1~CLK4 对应芯片 CLK0~CLK3）
 *******************************************************************************
 */
#ifndef __SI5351_H_
#define __SI5351_H_

#define SI5351_CH_NUM        4
#define SI5351_FREQ_AUTO     0xFFFF   /* 自适应速率，暂定关闭该路时钟输出 */

/* 返回值 */
#define SI5351_OK            0
#define SI5351_ERR_IIC       1
#define SI5351_ERR_PARAM     2
#define SI5351_ERR_AUTO      3        /* AUTO 模式，该路时钟已关闭 */

void si5351_init(void);
unsigned char si5351_set_freq(unsigned char ucCh,unsigned int dwKhz);
void si5351_set_rate_n(unsigned char ucCh,unsigned int dwN);
void si5351_output_enable(unsigned char ucMask);
void si5351_reset(void);
unsigned char si5351_read_reg(unsigned char ucReg,unsigned char *pucVal);

#endif
