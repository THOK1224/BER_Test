/**
 *******************************************************************************
 * @file  drv_timer.h
 * @brief 1ms 系统定时器与毫秒时间戳接口
 *******************************************************************************
 */
#ifndef __DRV_TIMER_H_
#define __DRV_TIMER_H_

void timer0_init(void);
unsigned int get_timestamp(void);
unsigned int sys_time_passed(unsigned int dwlastTime);

#endif
