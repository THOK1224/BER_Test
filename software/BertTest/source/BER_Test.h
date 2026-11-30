/**
 *******************************************************************************
 * @file  BER_Test.h
 * @brief 顶层误码测试模块
 * 说明: 只保留顶层需要的定义；通道数据和配置接口见 xdsl_string.h
 *******************************************************************************
 */
#ifndef __BER_TESTER_H
#define __BER_TESTER_H

#include "xdsl_string.h"
#include "drv_fpga.h"
#include "drv_timer.h"
#include "drv_uart.h"
#include "logger.h"

/* 旧工程遗留的空接口声明，没有定义，保留备用 */
void phydev_init(void);
void  SerialDev_RxTask (void);

#endif
