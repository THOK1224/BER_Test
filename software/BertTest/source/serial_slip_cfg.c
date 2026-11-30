/**
 *******************************************************************************
 * @file  serial_slip_cfg.c
 * @brief 模块配置协议：按 SLIP 帧下发通道参数，解析模块状态上报
 * 说明: 4 路模块各占一个 9600 串口；帧格式见模块通信协议文档
 *******************************************************************************
 */
#include "drv_fpga.h"
#include "drv_timer.h"
#include "logger.h"
#include "slip.h"
#include "serial_slip_cfg.h"
#include "xdsl_string.h"

 struct _serial_cfg_t 
{	
	unsigned int dwTimetick;
	unsigned int dwdev;
} ;

/* 配置协议命令字 */
#define SLIP_CMD_SET_PARAM      0x50
#define SLIP_CMD_GET_PARAM      0x52

#define SLIP_CMD_SET_PARAM_ACK      0x51
#define SLIP_CMD_GET_PARAM_ACK      0x53


#define	SLIP_CMD_QUERY			0x61
#define SLIP_CMD_REPORT_STATUS	0x62

#define SLIP_CMD_VERSION		0x70
#define SLIP_CMD_VERSION_ACK	0x71
#define SLIP_CMD_PW_PARAM_TEST			0x80
#define SLIP_CMD_PW_PARAM_TEST_ACK		0x81

static struct _serial_cfg_t s_serial_cfg[4];
static unsigned char ucsendbuf[100];
static unsigned char ucSN =0;
static unsigned char uvboard_type =0;

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：通道映射、协议组帧
 *
 * ==========================================================================*/
/**
 * @brief 逻辑通道号转配置串口
 * @param dwchan 逻辑通道号
 * @return 串口编号，无对应串口返回 UARTDEV_MAX
 */
static unsigned char logic_chan2dev(unsigned int dwchan)
{
	unsigned char ucdev;
	
	if(0x44==uvboard_type)// 四路共用一个配置串口
	{		
		ucdev = UARTDEV_CFG1;		
	}
	else if(0x42==uvboard_type)// 两路共用一个配置串口
	{	
		if(dwchan<=1)	
		{
			ucdev =UARTDEV_CFG1;
		}
		else
		{
			ucdev =UARTDEV_MAX;
		}
	}
	else // 新板：4 路模块各占一个串口，逻辑通道与 UARTDEV_CFG0~CFG3 一一对应
	{
		if(dwchan < 4)
		{
			ucdev = UARTDEV_CFG0 + dwchan;
		}
		else
		{
			ucdev =UARTDEV_MAX;
		}
	}
	return ucdev;
}
/**
 * @brief 逻辑通道号转模块上的物理通道号
 */
static unsigned char logic_chan_to_phy_chan(unsigned int dwchan)
{
	unsigned char ucphy_chan;
	
	if(0x44==uvboard_type)
	{
		ucphy_chan = dwchan & 0x03;
	}
	else if(0x42==uvboard_type) 
	{
		ucphy_chan = dwchan & 0x01;
	}
	else  // 新板：逻辑通道就是模块上的物理通道
	{
		ucphy_chan = dwchan & 0x03;
	}
	return ucphy_chan;
}
/**
 * @brief 模块物理通道号转逻辑通道号
 */
static unsigned char phy_chan_to_logic_chan(unsigned int ucdev,unsigned int dwchan)
{
	unsigned char uclogic_chan;
	
	if(0x44==uvboard_type)
	{
		uclogic_chan = dwchan & 0x03;
	}
	else if(0x42==uvboard_type)
	{
		dwchan = dwchan & 0x01;
		if(ucdev==1)
		{
			uclogic_chan = dwchan ;
		}
		else
		{
			uclogic_chan = dwchan + 0x02;
		}
	}
	else // 新板：按收到数据的串口反推逻辑通道
	{
		uclogic_chan = ucdev - UARTDEV_CFG0;
	}
	return uclogic_chan;
}

/**
 * @brief 下发 PW 测试模式参数帧
 */
 static void serial_cmd_set_PW_test_mode(unsigned char ucdev,xdsl_param_t *param)
 {
	 unsigned char len =0;	 
	 unsigned char ucrate;
	 
	 ucSN++;
	 ucSN = ucSN & 0xfb;

	 ucsendbuf[len++] = SLIP_CMD_PW_PARAM_TEST;
	 ucsendbuf[len++] = ucSN;
	 
	 ucsendbuf[len++] = logic_chan_to_phy_chan(param->dwchan);// 物理通道号
	 ucsendbuf[len++] = param->ucstu_x;
	 ucrate = param->ucrate&0xff;
	 ucsendbuf[len++] = ucrate;
	 ucrate = (param->ucrate>>8)&0xff;
	 ucsendbuf[len++] = ucrate;
	 //ucsendbuf[len++] = param->ucloop;
	 ucsendbuf[len++] = param->ucftm;
	 ucsendbuf[len++] = 0x55;

	 slip_transmit(ucdev,ucsendbuf,len);

 }
/* ============================================================================
 *
 * 【第 2 层】对外接口区：参数下发与查询
 *
 * ==========================================================================*/
/**
 * @brief 下发通道参数，PW 制式走专用帧
 * @param param 通道参数
 */
void serial_cmd_set_param(xdsl_param_t *param)
 {
	 unsigned char len =0;	 
 	 unsigned char ucdev;
	 unsigned char ucrate;
	 
	 ucdev = logic_chan2dev(param->dwchan);
	 if(ucdev >= UARTDEV_MAX)// 无对应串口
	 {
		 return ;
	 }
	
	 
	 if(1==param->ucftm)// PW 制式走专用帧
	 {
		 serial_cmd_set_PW_test_mode(ucdev,param);
		 return ;
	 }
	 ucSN++;
	 ucSN = ucSN & 0xfb;
	 ucsendbuf[len++] = SLIP_CMD_SET_PARAM;
	 ucsendbuf[len++] = ucSN;
	 
	 ucsendbuf[len++] = logic_chan_to_phy_chan(param->dwchan);// 物理通道号
	 ucsendbuf[len++] = param->ucstu_x;
	 ucrate = param->ucrate&0xff;
	 ucsendbuf[len++] = ucrate;
	 ucrate = (param->ucrate>>8)&0xff;
	 ucsendbuf[len++] = ucrate;

	// ucsendbuf[len++] = param->ucloop;
	 ucsendbuf[len++] = param->ucftm;

	 slip_transmit(ucdev,ucsendbuf,len);
 
 }

/**
 * @brief 请求读取模块当前参数
 * @param uchan 逻辑通道号
 */
 void serial_cmd_get_param(unsigned char uchan)
 {
	 unsigned char len =0;	 
 	 unsigned char ucdev;
	 
	 ucdev = logic_chan2dev(uchan);
	 
	
	 ucSN++;
	 ucSN = ucSN & 0xfb;

	 ucsendbuf[len++] = SLIP_CMD_GET_PARAM;
	 ucsendbuf[len++] = ucSN;
	 
	 ucsendbuf[len++] = logic_chan_to_phy_chan(uchan);// 物理通道号


	slip_transmit(ucdev,ucsendbuf,len);
 
 }


/* ============================================================================
 *
 * 【第 3 层】接收处理与初始化区：状态上报解析、模块初始化
 *
 * ==========================================================================*/
/**
 * @brief 处理模块应答与状态上报帧
 * @param parg 串口配置上下文
 * @param prxbuff 帧数据
 * @param dwrxlen 帧长度
 */
 static void serial_cfg_msg_proc(void *parg,const unsigned char *prxbuff,unsigned int dwrxlen)
{   
	struct _serial_cfg_t *pserial_cfg = parg;
	unsigned short uwlogic_chan;

	xdsl_status_t tstatus;
	xdsl_param_t tparam;
	if(pserial_cfg)
	{
		 switch(prxbuff[0])// 命令字
		   {
			   case SLIP_CMD_SET_PARAM_ACK:
			   case SLIP_CMD_PW_PARAM_TEST_ACK:
					if(dwrxlen==5)
					{
						uwlogic_chan = phy_chan_to_logic_chan(pserial_cfg->dwdev,prxbuff[2]);
						//if(0==prxbuff[3])
					
					}
					break;
			   case SLIP_CMD_REPORT_STATUS:
			   		if(dwrxlen==8)
				   {   	
				   		#if SERIAL_CFG_NX64
						tstatus.dwchan = phy_chan_to_logic_chan(pserial_cfg->dwdev,prxbuff[2]);					
						tstatus.ucstu_x = prxbuff[3];
						tstatus.ucrate = prxbuff[5];
						tstatus.ucrate <= 8;
						tstatus.ucrate |= prxbuff[4];
						//tstatus.ucloop = prxbuff[5];					
						tstatus.ucxdsl_mode = prxbuff[6];
						tstatus.uclinkst = prxbuff[7];
						tstatus.enable = 1;
						
						#else
			   			tstatus.dwchan = phy_chan_to_logic_chan(pserial_cfg->dwdev,prxbuff[2]);					
						tstatus.ucstu_x = prxbuff[3];
						tstatus.ucrate = prxbuff[4];
						tstatus.ucloop = prxbuff[5];					
						tstatus.ucxdsl_mode = prxbuff[6];
						tstatus.uclinkst = prxbuff[7];//link_st_change(prxbuff[7]);
						tstatus.enable = 1;
						#endif
						xdsl_status_update(&tstatus);
			   		}
			   		break;
			  case SLIP_CMD_GET_PARAM_ACK:
			  		if(dwrxlen==7)
				   {   
				   		#if SERIAL_CFG_NX64
						tparam.dwchan = phy_chan_to_logic_chan(pserial_cfg->dwdev,prxbuff[2]);
				   		tparam.ucstu_x = prxbuff[3];
						tparam.ucrate = prxbuff[5];
						tparam.ucrate <<=8;
						tparam.ucrate |= prxbuff[4]
						//tparam.ucloop = prxbuff[5];					
						tparam.ucftm = prxbuff[6];
						tparam.enable = 1;
						#else
				   		tparam.dwchan = phy_chan_to_logic_chan(pserial_cfg->dwdev,prxbuff[2]);
				   		tparam.ucstu_x = prxbuff[3];
						tparam.ucrate = prxbuff[4];
						tparam.ucloop = prxbuff[5];					
						tparam.ucftm = prxbuff[6];
						tparam.enable = 1;
						#endif
						
						//serial_line_param_cmp(&tparam);
			  	   }
			  		break;
			   case SLIP_CMD_QUERY:
			  case SLIP_CMD_VERSION: // 版本应答
			  	
				   break;
			  default:
			   break;
		   }
	}
}
 static void serial_cfg_msg_poll(void *parg)
 {

 }


/**
 * @brief 在两路配置串口上注册 SLIP，并读取板型
 */
 void serial_slip_cfg_init(void)
{
	unsigned int udev;
	unsigned char ucdev_tab[4] = {UARTDEV_CFG0,UARTDEV_CFG1,UARTDEV_CFG2,UARTDEV_CFG3};
	for(udev =0;udev<4;udev++)
	{
		s_serial_cfg[udev].dwTimetick = get_timestamp();
		s_serial_cfg[udev].dwdev = ucdev_tab[udev];
		slip_register(s_serial_cfg[udev].dwdev,serial_cfg_msg_proc,serial_cfg_msg_poll,(void *)&s_serial_cfg[udev]);
	}

	LOG(LOG_INFO,"slip_cfg_init!");
	
	uvboard_type = fpga_get_version();
}


