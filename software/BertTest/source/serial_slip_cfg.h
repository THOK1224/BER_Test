/**
 *******************************************************************************
 * @file  serial_slip_cfg.h
 * @brief 模块配置协议：参数下发与状态上报的数据结构
 *******************************************************************************
 */
#ifndef __serial_slip_cfg_h
#define __serial_slip_cfg_h

typedef struct _xdsl_param
{
	unsigned int dwchan;
	unsigned char enable;
	unsigned char ucftm;
	unsigned char ucloop;
	unsigned char ucstu_x;
	unsigned short ucrate;
	
}xdsl_param_t;

typedef struct _xdsl_status
{
	unsigned int dwchan;
	unsigned char enable;
	unsigned char ucxdsl_mode;
	unsigned char ucloop;
	unsigned short ucrate;
	unsigned char ucstu_x;
	unsigned char uclinkst;
	
}xdsl_status_t;
 void serial_cmd_set_param(xdsl_param_t *param);
 void serial_cmd_get_param(unsigned char uchan);
 void serial_slip_cfg_init(void);
#endif
