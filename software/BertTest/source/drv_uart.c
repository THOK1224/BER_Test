/**
 *******************************************************************************
 * @file  drv_uart.c
 * @brief 7 路 Avalon UART 驱动：中断收、环形缓冲、轮询派发、阻塞发送
 * 说明: 中断只负责存字节，字节由 drv_uart_task() 轮询交给回调处理
 *******************************************************************************
 */
#include <stdarg.h>
#include <stdio.h>
#include "drv_uart.h"
#include "alt_types.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_timer_regs.h"
#include "sys/alt_irq.h"
#include "system.h"
#include "cmdline.h"


/* UART 寄存器映射（Avalon UART） */
typedef struct
{
	union
	{
		struct
		{
		 volatile unsigned long int RECEIVE_DATA:8;
		 volatile unsigned long int NC:24;
		}BITS;
		volatile unsigned long int WORD;
	}RXDATA;

	union
	{
		struct
		{
		 volatile unsigned long int TRANSMIT_DATA:8;
		 volatile unsigned long int NC:24;
		}BITS;
		volatile unsigned long int WORD;
	}TXDATA;

	union
	{
		struct
		{
			volatile unsigned long int PE:1;
			volatile unsigned long int FE:1;
			volatile unsigned long int BRK:1;
			volatile unsigned long int ROE:1;
			volatile unsigned long int TOE:1;
			volatile unsigned long int TMT:1;
			volatile unsigned long int TRDY:1;
			volatile unsigned long int RRDY:1;
			volatile unsigned long int E:1;
			volatile unsigned long int NC:1;
			volatile unsigned long int DCTS:1;
			volatile unsigned long int CTS:1;
			volatile unsigned long int EOP:1;
			volatile unsigned long int NC1:19;
		}BITS;
		volatile unsigned long int WORD;
	}STATUS;

	union
		{
			struct
			{
				volatile unsigned long int IPE:1;
				volatile unsigned long int IFE:1;
				volatile unsigned long int IBRK:1;
				volatile unsigned long int IROE:1;
				volatile unsigned long int ITOE:1;
				volatile unsigned long int ITMT:1;
				volatile unsigned long int ITRDY:1;
				volatile unsigned long int IRRDY:1;
				volatile unsigned long int IE:1;
				volatile unsigned long int TRBK:1;
				volatile unsigned long int IDCTS:1;
				volatile unsigned long int RTS:1;
				volatile unsigned long int IEOP:1;
				volatile unsigned long int NC:19;
			}BITS;
			volatile unsigned long int WORD;
		}CONTROL;

		union
		{
			struct
			{
				volatile unsigned long int BAUD_RATE_DIVISOR :16;
				volatile unsigned long int NC :16;
			}BITS;
			volatile unsigned long int WORD;
		}DIVISOR;
}T_UART_REG;


#ifndef UART0
#define UART0 ((T_UART_REG *)UART0_BASE)
#else
#error error:UART0 have been define!
#endif

#ifndef UART1
#define UART1 ((T_UART_REG *)UART1_BASE)
#else
#error error:UART1 have been define!
#endif

#ifndef UART2
#define UART2 ((T_UART_REG *)UART2_BASE)
#else
#error error:UART2 have been define!
#endif

#ifndef UART3
#define UART3 ((T_UART_REG *)UART3_BASE)
#else
#error error:UART3 have been define!
#endif


#ifndef UART_DBG
#define UART_DBG ((T_UART_REG *)UART_DBG_BASE)
#else
#error error:UART_DBG have been define!
#endif


#ifndef UART_BLT
#define UART_BLT ((T_UART_REG *)UART_BLT_BASE)
#else
#error error:UART_BLT have been define!
#endif

#ifndef UART_PC
#define UART_PC ((T_UART_REG *)UART_PC_BASE)
#else
#error error:UART_PC have been define!
#endif

#define UART_BUF_LEN 128
#define UART_BUF_MSK (UART_BUF_LEN - 1)


typedef struct _uart_state_t
{
  volatile T_UART_REG *pUARTDEV;
  uart_cb_t *pfuart_proc;
  uart_poll_cb_t *poll;
  void *parg;
  unsigned int dwbaudrate;
  volatile unsigned int rx_wr_index;        /* 接收缓冲写指针 */
  volatile unsigned int rx_rd_index;          /* 接收缓冲读指针 */
   unsigned char  rx_buf[UART_BUF_LEN]; /* 接收环形缓冲 */

} uart_state_t;

static uart_state_t s_uart_dev_t[UARTDEV_MAX];

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：接收中断与串口初始化
 *
 * ==========================================================================*/
/**
 * @brief 接收中断：只把收到的字节存入环形缓冲
 */
 static void  UART_IRQHandler(void *pcontext)
 {
	 
	 unsigned char tmp_char;
	 uart_state_t *puartdev = (uart_state_t *)pcontext;

	 if(puartdev && puartdev->pUARTDEV)
	 {
	 
		 if(puartdev->pUARTDEV->STATUS.BITS.RRDY)
		 {
			 tmp_char = puartdev->pUARTDEV->RXDATA.BITS.RECEIVE_DATA;
			 puartdev->rx_buf[puartdev->rx_wr_index] = tmp_char;
			puartdev->rx_wr_index++;
			puartdev->rx_wr_index = puartdev->rx_wr_index & UART_BUF_MSK;
	 
		 }
	 }
 }


 // 波特率由设备表给定，运行中不改
/**
 * @brief 按设备表波特率写分频寄存器并开接收中断
 * @param pdev 串口设备
 */
 static void Uart_init(uart_state_t *pdev)
 {
 	if(pdev && pdev->pUARTDEV)
 	{
	 	
		 pdev->pUARTDEV->DIVISOR.WORD =(unsigned int)(ALT_CPU_FREQ/ pdev->dwbaudrate +0.5);
		 pdev->pUARTDEV->CONTROL.BITS.IRRDY =1;
		 pdev->pUARTDEV->STATUS.WORD =0;
 	}
 }
 


/* ============================================================================
 *
 * 【第 2 层】初始化与设备注册区：设备注册、串口初始化、轮询
 *
 * ==========================================================================*/
/**
 * @brief 注册设备的字节回调与轮询回调
 * @param ucdev 串口编号
 * @param puart_proc 字节回调
 * @param puart_poll 轮询回调
 * @param parg 回调参数
 */
void drv_uart_register(unsigned char ucdev,uart_cb_t *puart_proc,uart_poll_cb_t *puart_poll,void *parg)
 {
	 // 重复注册直接覆盖
	 if(ucdev <UARTDEV_MAX)
	 {
		 s_uart_dev_t[ucdev].pfuart_proc = puart_proc;
		 s_uart_dev_t[ucdev].poll = puart_poll;
		 s_uart_dev_t[ucdev].parg = parg;
	 }
 }

/**
 * @brief 配置 7 路串口并注册接收中断
 */
void drv_uart_init(void)
{
	uart_state_t *pdev;
	int i;


	// 调试串口
	s_uart_dev_t[UARTDEV_DBG].pUARTDEV = ( T_UART_REG *)UART_DBG; 
	s_uart_dev_t[UARTDEV_DBG].dwbaudrate = 115200;

	// 4 路模块配置串口，9600
	s_uart_dev_t[UARTDEV_CFG0].pUARTDEV = ( T_UART_REG *)UART0; 
	s_uart_dev_t[UARTDEV_CFG0].dwbaudrate = 9600; 

	s_uart_dev_t[UARTDEV_CFG1].pUARTDEV = ( T_UART_REG *)UART1; 
	s_uart_dev_t[UARTDEV_CFG1].dwbaudrate = 9600; 

	s_uart_dev_t[UARTDEV_CFG2].pUARTDEV = ( T_UART_REG *)UART2; 
	s_uart_dev_t[UARTDEV_CFG2].dwbaudrate = 9600; 

	s_uart_dev_t[UARTDEV_CFG3].pUARTDEV = ( T_UART_REG *)UART3; 
	s_uart_dev_t[UARTDEV_CFG3].dwbaudrate = 9600; 

	// BLT 口
	s_uart_dev_t[UARTDEV_BULTH].pUARTDEV = ( T_UART_REG *)UART_BLT; 
	s_uart_dev_t[UARTDEV_BULTH].dwbaudrate = 115200; 

	
	// PC 口
	s_uart_dev_t[UARTDEV_PC].pUARTDEV = ( T_UART_REG *)UART_PC; 
	s_uart_dev_t[UARTDEV_PC].dwbaudrate = 115200; 
	
	for(i=0;i<UARTDEV_MAX;i++)
	{
		pdev = &s_uart_dev_t[i];
		pdev->rx_wr_index =0;
		pdev->rx_rd_index =0;
		pdev->pfuart_proc = (uart_cb_t  *)0;
		pdev->poll = (uart_poll_cb_t  *)0;
		pdev->parg = 0;
		Uart_init(pdev);
	}

	// 注册各串口的接收中断
	alt_ic_isr_register(UART_DBG_IRQ_INTERRUPT_CONTROLLER_ID,UART_DBG_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_DBG]),0x0);
	alt_ic_isr_register(UART0_IRQ_INTERRUPT_CONTROLLER_ID,UART0_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_CFG0]),0x0);
	alt_ic_isr_register(UART1_IRQ_INTERRUPT_CONTROLLER_ID,UART1_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_CFG1]),0x0);
	alt_ic_isr_register(UART2_IRQ_INTERRUPT_CONTROLLER_ID,UART2_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_CFG2]),0x0);
	alt_ic_isr_register(UART3_IRQ_INTERRUPT_CONTROLLER_ID,UART3_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_CFG3]),0x0);
	alt_ic_isr_register(UART_BLT_IRQ_INTERRUPT_CONTROLLER_ID,UART_BLT_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_BULTH]),0x0);
	alt_ic_isr_register(UART_PC_IRQ_INTERRUPT_CONTROLLER_ID,UART_PC_IRQ,UART_IRQHandler,((void *)&s_uart_dev_t[UARTDEV_PC]),0x0);
		 
	// 命令行初始化
	serial_cli_init();
}

/**
 * @brief 轮询一个设备：派发已收字节，再调用设备 poll 回调
 */
void drv_uart_task(void)
{
	uart_state_t *pdev;
	static unsigned int dwdev=0;
	
	dwdev++;
	if(dwdev>=UARTDEV_MAX)
		dwdev = 0;
		
	pdev = &s_uart_dev_t[dwdev];
	if(pdev->pfuart_proc)
	{
		while(pdev->rx_wr_index!=pdev->rx_rd_index)
		{
			pdev->pfuart_proc(pdev->parg,pdev->rx_buf[pdev->rx_rd_index]);
			pdev->rx_rd_index++;
			pdev->rx_rd_index = pdev->rx_rd_index & UART_BUF_MSK;
		}
	}

	if(pdev->poll)
	{
		pdev->poll(pdev->parg);
	}

}

/* ============================================================================
 *
 * 【第 3 层】对外接口区：发送与调试输出
 *
 * ==========================================================================*/
/**
 * @brief 阻塞发送一个字节，超时后放弃
 * @param uwdev 串口编号
 * @param uctxdata 待发数据
 */
void uart_write_byte(unsigned short uwdev,const unsigned char uctxdata)
{
	unsigned int dwTimeOut=0;
	volatile T_UART_REG *pUARTDEV;

   if(UARTDEV_MAX>uwdev)
   {
	   pUARTDEV = ( T_UART_REG *)s_uart_dev_t[uwdev].pUARTDEV;
		pUARTDEV->TXDATA.BITS.TRANSMIT_DATA = uctxdata;
		do
	   {
		   dwTimeOut++;
		   if(dwTimeOut>8000)// 发送超时保护
			   break;
		   
	   } while(!pUARTDEV->STATUS.BITS.TRDY); 
   }
}

/**
 * @brief 阻塞发送一段数据
 * @param uwdev 串口编号
 * @param pstr 数据指针
 * @param dwlen 长度
 */
void uart_write_nbytes(unsigned short uwdev,const unsigned char *pstr,unsigned int dwlen)
{
	unsigned int i =0;
	if(UARTDEV_MAX>uwdev)
	{
		for(i=0;i<dwlen;i++)
		{

			uart_write_byte(uwdev,pstr[i]);

		}
	}
}
/**
 * @brief 调试口输出一个字符，供日志使用
 */
void log_dbg_out(unsigned char chr)
{
	uart_write_byte(UARTDEV_DBG,  chr);
}

