/**
 *******************************************************************************
 * @file  xdsl_string.c
 * @brief 通道配置与状态：参数表、通道数据、参数下发、状态更新
 * 说明: 通道数据只在本文件读写；菜单和协议层通过 xdsl_string.h 的接口访问
 *******************************************************************************
 */
#include "xdsl_string.h"
#include "drv_fpga.h"
#include "logger.h"
#include "serial_menu.h"
#include "si5351.h"

/* ============================================================================
 *
 * 【表与变量区】速率档位表、显示字符串、制式/模式参数表、通道数据
 *
 * ==========================================================================*/

const unsigned int s_menu_rate_tab[13]={128,256,512,1024,2048,4096,8192,320,10240,16384,20480,25216,0xffff};

const unsigned int s_xdsl_rate_tab[12]={128,256,512,1024,2048,4096,8192,320,10240,16384,20480,25216};

const char *pstrLinestate[]={"链路断开","连接成功","训练中...","链路故障","线路不存在"};

/* 制式表：下标对应 SHDSL_FTM_ZW~SHDSL_FTM_JGW
 * 战网不限速率，320k 切过去时改成 256k；
 * 专网/地域网/机骨网上限 2048k、不支持自适应；HF 上限 2048k 但允许自适应 */
const menu_ftm_t s_menu_ftm[MENU_FTM_NUM]=
{
	{"战网",   0xffff, 1, 320, 256},
	{"专网",   2048,   0, 0,   0},
	{"HF",     2048,   1, 0,   0},
	{"地域网", 2048,   0, 0,   0},
	{"机骨网", 2048,   0, 0,   0},
};

/* 模式表：下标对应 CO_MODE/CPE_MODE/AUTO_MODE，自动模式 FPGA 侧未实现 */
const menu_mode_t s_menu_mode[MENU_MODE_NUM]=
{
	{"主模式", 1},
	{"从模式", 1},
	{"自动",   0},
};

#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))
_Static_assert(ARRAY_SIZE(s_menu_ftm) == MENU_FTM_NUM, "s_menu_ftm size != MENU_FTM_NUM");
_Static_assert(ARRAY_SIZE(s_menu_mode) == MENU_MODE_NUM, "s_menu_mode size != MENU_MODE_NUM");

static line_t tline[LINE_NUM];

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：速率换算、FPGA 配置字组装
 *
 * ==========================================================================*/
/**
 * @brief 速率值转速率档位下标
 * @param uwrate 速率值，单位 kbps
 * @return 档位下标 0~11；未匹配返回 3
 */
static unsigned char rate_to_index(unsigned short uwrate)
{
	unsigned char ucrate;

	for(ucrate =0;ucrate <12;ucrate++)
	{
		if(uwrate==s_xdsl_rate_tab[ucrate])
		{
			return ucrate;
		}
	}

	return 3;// 未匹配时默认 1024k 档位
}

/**
 * @brief 速率档位下标转速率值
 * @return 速率值（kbps）；下标越界返回 1024
 */
static unsigned int index_to_rate(unsigned char ucrate_inx)
 {

	 if(ucrate_inx<12)
 	{
		return s_xdsl_rate_tab[ucrate_inx];
 	}
	else
 	{
		 return 1024;// 未匹配时默认 1024k
 	}
	
 }
  /*
	  [ bit31~bit28, bit27~bit24,    bit23~bit16,       bit15~bit0 ]
	  [   co/cpe ,	     ftm	 ,	   rate_idx           rateN64  ]
  */
/**
 * @brief 按通道参数组装配置字并写入 FPGA
 * @param ptline 通道数据
 */
  static void fpga_line_cfg_io(line_t *ptline)
  {
	  unsigned int uwio_cfg =0;
	  unsigned int dwtmp;

	  // 速率 N×64
	  uwio_cfg = ptline->uwrate/64;
	  // 速率档位下标
	  dwtmp = rate_to_index(ptline->uwrate);
	  uwio_cfg|= (dwtmp<<16);
	  // 线路制式
	  dwtmp = ptline->uwftm;
	  uwio_cfg|= (dwtmp<<24);
	  // 主从模式
	  dwtmp = ptline->uwmode;
	  uwio_cfg|= (dwtmp<<28);
	  fpga_set_chan_cfg(ptline->uwchan,uwio_cfg);
  }

/**
 * @brief 通道参数同时下发到 FPGA 和线路模块
 * @param ptline 通道数据
 */
static void mdsl_line_cfg(line_t *ptline)
{
	xdsl_param_t taram;

	// 先写 FPGA 通道配置
	fpga_line_cfg_io(ptline);
	// 再下发线路模块参数
	taram.dwchan = ptline->uwchan;
	taram.enable = ptline->uwchan_en;
	taram.ucftm = ptline->uwftm;
	taram.ucloop =0;
	taram.ucstu_x = ptline->uwmode;

	serial_cmd_set_param(&taram);
	
}
/*
  void xdsl_param_check(xdsl_param_t *param)
 {
 	unsigned int ispeed;
	
	if(param->dwchan<LINE_NUM)
	{
		if(param->ucstu_x!=tline[param->dwchan].uwmode)
		{
			tline[param->dwchan].param_cfg_done = 0;
		}
		if(param->ucftm!=tline[param->dwchan].uwftm)
		{
			tline[param->dwchan].param_cfg_done = 0;
		}
		if(tline[param->dwchan].param_cfg_done)
		{
			#if SERIAL_CFG_NX64
			if(0==param->ucrate)
			{
				ispeed = RATE_AUTO;
			}
			else
			{
				ispeed = param->ucrate * 64;
			}
			
			#else
			if(0xff==param->ucrate)
			{
				ispeed = RATE_AUTO;
			}
			else
			{
				ispeed = index_to_rate(param->ucrate);
			}
			
			#endif
				
			if(ispeed!=tline[param->dwchan].uwrate)
			{
				tline[param->dwchan].param_cfg_done = 0;
			}
			if(tline[param->dwchan].param_cfg_done==0)
			screen_log("chan%d: param diffrent!\r\n",param->dwchan);
		}
		
	}
 }
*/

/* ============================================================================
 *
 * 【第 2 层】对外接口区：参数下发、状态更新、计数清零、数据访问
 *
 * ==========================================================================*/
/**
 * @brief 处理模块上报的状态：更新链路状态，自适应时把实速率回写 FPGA
 * @param pstatus 模块上报的状态
 */
 void xdsl_status_update(xdsl_status_t *pstatus)
{
	line_t line;
	int ispeed;
	
	if(pstatus->dwchan<LINE_NUM)
	{		
		tline[pstatus->dwchan].uwlink_state = pstatus->uclinkst;
		// 自适应速率/模式时，用模块回报的实速率回写 FPGA
		
		if((pstatus->uclinkst==1) || (pstatus->uclinkst==2))
		{
			if((RATE_AUTO==tline[pstatus->dwchan].uwrate) || (AUTO_MODE==tline[pstatus->dwchan].uwmode))
			{
				#if SERIAL_CFG_NX64
				ispeed = pstatus->ucrate * 64;
				#else

				ispeed = index_to_rate(pstatus->ucrate);

				#endif
			
				line.uwchan = pstatus->dwchan;
				line.uwrate = ispeed;
				line.uwmode = pstatus->ucstu_x;
				line.uwftm = tline[pstatus->dwchan].uwftm;
				line.uwchan_en = 1;			
				fpga_line_cfg_io(&line);
				
				tline[pstatus->dwchan].iadapt_rate = ispeed;
				tline[pstatus->dwchan].iadapt_mode = pstatus->ucstu_x;
				line_adapt_status_print(pstatus->dwchan);
				
			}
		}
	}
}

/**
 * @brief 参数有变化时下发给 FPGA 和线路模块
 * @param param 新参数
 */
 void xdsl_set_param(line_param_t *param)
 {
	 line_t *ptline;
	 
	 ptline = &tline[param->uwchan];
	 
	 if( (ptline->uwrate    == param->uwrate) &&
		 (ptline->uwmode    == param->uwmode) &&
		 (ptline->uwftm     == param->uwftm) &&
		 (ptline->uwchan_en == param->uwchan_en) )
	 {
		 return ;// 参数没变，不下发
	 }
 
	 ptline->uwrate    = param->uwrate;
	 ptline->uwmode    = param->uwmode;
	 ptline->uwftm     = param->uwftm;
	 ptline->uwchan_en = param->uwchan_en;
	 
	 mdsl_line_cfg(ptline);

	 // 线路时钟跟随通道速率；自适应模式暂定关闭该路输出
	 si5351_set_freq((unsigned char)param->uwchan,ptline->uwrate);
 
	 if(RATE_AUTO==ptline->uwrate)
	 {
		 LOG(LOG_INFO,"-->chan %d set speed: adapt,mode: %s,LineType: %s!\r\n",param->uwchan,\
		 s_menu_mode[ptline->uwmode].pstrName,\
		 s_menu_ftm[ptline->uwftm].pstrName);
	 }
	 else
	 {
		 LOG(LOG_INFO,"-->chan %d set speed %d kbps,mode: %s,LineType: %s!\r\n",param->uwchan,ptline->uwrate,\
		 s_menu_mode[ptline->uwmode].pstrName,\
		 s_menu_ftm[ptline->uwftm].pstrName);
	 }
 }

/**
 * @brief 清零指定通道的误码计数与统计时长
 * @param uwchan 通道号
 */
void xdsl_reset_counts(unsigned char uwchan)
{
	line_t *ptline;
	ptline = &tline[uwchan];
	
	fpga_clr_chan_bert_cnts(uwchan);
	ptline->ibiterr = 0.0f;
	ptline->dwbert_sync_cnts =0;
	ptline->dwbert_sync_status =0;
	ptline->dwbiterrsum =0;
	ptline->dwbitsum =0;
	ptline->runtimer.ucHour =0;
	ptline->runtimer.ucminute =0;
	ptline->runtimer.seconds =0;
	ptline->runtimer.millisecond =0;
	
}

/**
 * @brief 取通道数据指针
 * @param uwchan 通道号
 * @return 通道数据指针，菜单读取和 BERT 写结果都通过它
 */
line_t * bert_get_line_fd(unsigned short uwchan)
{
	line_t *ptline;
	ptline = &tline[uwchan];
	return ptline;
}

/* ============================================================================
 *
 * 【第 3 层】初始化区
 *
 * ==========================================================================*/
/**
 * @brief 通道数据复位为默认参数并下发
 */
void xdsl_init(void)
{
	int i;
	line_t *ptline;

	// 默认参数：1024k、主模式、战网、通道使能
	for(i =0;i<LINE_NUM;i++)
	{
		ptline = &tline[i];
		
		ptline->uwchan = i; 
		ptline->uwrate = 1024;
		ptline->uwmode = CO_MODE;
		ptline->uwftm = SHDSL_FTM_ZW;
		ptline->uwchan_en = 1;
		
		ptline->dwbert_sync_cnts = 0;
		ptline->dwbert_sync_status =0;
		ptline->dwbiterrsum = 0;
		ptline->ibiterr = 0.0f;
		ptline->runtimer.millisecond =0;
		ptline->runtimer.seconds =0;
		ptline->runtimer.ucminute =0;
		ptline->runtimer.ucHour =0;

		ptline->uwlink_state = LINK_BREAK;
		
		ptline->dwtimetick =0;
		ptline->iadapt_rate = 1024;
		ptline->iadapt_mode = ptline->uwmode;
			
		mdsl_line_cfg(ptline);
		// 每路输出时钟跟随通道速率（默认 1024k）
		si5351_set_freq((unsigned char)i,ptline->uwrate);
	}

}

