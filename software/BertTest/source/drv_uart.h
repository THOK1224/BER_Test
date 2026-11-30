/**
 *******************************************************************************
 * @file  drv_uart.h
 * @brief UART 驱动接口：设备注册、轮询、发送
 * 说明: UARTDEV_ID 的顺序必须与 drv_uart.c 中的设备表一致
 *******************************************************************************
 */
#ifndef __DRV_UART_H_
#define __DRV_UART_H_

#include "system.h"

#define SERIAL_MENUCFG 1

typedef void uart_cb_t(void *parg,const unsigned char chr);
typedef void uart_poll_cb_t(void *parg);


/* 串口设备编号：DBG 调试口、CFG0~3 模块配置口、BULTH BLT 口、PC 口
 * 顺序必须与 drv_uart.c 的设备表一致
 */
typedef enum
{
	
	UARTDEV_DBG=0,
	UARTDEV_CFG0,
	UARTDEV_CFG1,
	UARTDEV_CFG2,
	UARTDEV_CFG3,
	UARTDEV_BULTH,
	UARTDEV_PC,
	UARTDEV_MAX,
}UARTDEV_ID;




void log_dbg_out(unsigned char);
void uart_write_nbytes(unsigned short uwdev,const unsigned char *pstr,unsigned int dwlen);
void uart_write_byte(unsigned short uwdev,const unsigned char uctxdata);
void drv_uart_register(unsigned char ucdev,uart_cb_t *puart_proc,uart_poll_cb_t *puart_poll,void *parg);
void drv_uart_init(void);
void drv_uart_task(void);



#endif
