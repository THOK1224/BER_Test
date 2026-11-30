/**
 *******************************************************************************
 * @file  drv_timer.c
 * @brief 1ms 系统定时器与毫秒时间戳
 * 说明: 定时器中断里只做时间戳累加；读时间不加临界区，32 位无符号自增回绕靠减法处理
 *******************************************************************************
 */
#include "alt_types.h"
#include "altera_avalon_timer_regs.h"
#include "sys/alt_irq.h"
#include "system.h"
#include "drv_timer.h"

static volatile unsigned int s_dwtimestamp =0;

/* 1ms 定时中断：时间戳加一，清中断标志 */
static void timer0_hander_ISR(void *pvcontext)
{
	s_dwtimestamp++;
	
	IOWR_ALTERA_AVALON_TIMER_STATUS(TIMER_BASE,0);
}

/**
 * @brief 初始化 1ms 系统定时器并开中断
 */
void timer0_init(void)
{
	alt_ic_isr_register(TIMER_IRQ_INTERRUPT_CONTROLLER_ID,
				TIMER_IRQ,timer0_hander_ISR,NULL,0x0);
	IOWR_ALTERA_AVALON_TIMER_CONTROL(TIMER_BASE,0x07);// 启动定时器并开中断
}

/**
 * @brief 取当前系统时间戳（ms）
 */
unsigned int get_timestamp(void)
{
	return s_dwtimestamp;
}

/**
 * @brief 距上次调用的毫秒差，溢出由无符号减法处理
 * @param dwlastTime 上次的时间戳
 */
#if 0
const unsigned int UINT_MAX32 = 0xFFFFFFFF;
unsigned int sys_time_passed(unsigned int dwlastTime)
 {
	 
	 unsigned int dwTimeDiff;
	 unsigned int dwtickt;
 
	 dwtickt = g_timestamp;
	 // 不会溢出
	 if (dwlastTime <= dwtickt)
	 {
		 dwTimeDiff =(dwtickt - dwlastTime);
	 }
	 else
	 {
		 dwTimeDiff= (UINT_MAX32 - dwlastTime + 1);// 溢出时补偿
		 dwTimeDiff += dwtickt;
	 }
	 
	 return dwTimeDiff;
 }
#else
   
unsigned int sys_time_passed(unsigned int dwlastTime)
 {
	 return (s_dwtimestamp - dwlastTime);
 } 
#endif
