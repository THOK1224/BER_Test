/**
 *******************************************************************************
 * @file  drv_iic.h
 * @brief I2C 主机驱动（PIO 位翻转）
 * 说明: SCL 用 iic_clk（FPGA 引脚 P1），SDA 用 iic_sda（P2）；
 *       Si5351A 的 OE（R1）暂未接入软件，接口先占位
 *******************************************************************************
 */
#ifndef __DRV_IIC_H_
#define __DRV_IIC_H_

/* 返回值 */
#define IIC_OK           0
#define IIC_ERR_NACK     1
#define IIC_ERR_PARAM    2

void iic_init(void);
unsigned char iic_write_reg(unsigned char ucDev,unsigned char ucReg,const unsigned char *pucData,unsigned int dwLen);
unsigned char iic_read_reg(unsigned char ucDev,unsigned char ucReg,unsigned char *pucData,unsigned int dwLen);
void iic_set_oe(unsigned char ucEnable);

#endif
