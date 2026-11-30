/**
 *******************************************************************************
 * @file  xdsl_string.h
 * @brief 通道配置与状态：通道数据结构、参数表、通道接口
 * 说明: 通道数据、参数下发、状态更新、计数清零都在本模块；
 *       菜单和协议层通过本头文件访问通道，不再依赖 BER_Test
 *******************************************************************************
 */
#ifndef __xdsl_string_h
#define __xdsl_string_h

#include "serial_slip_cfg.h"

/* 通道数与速率约定 */
#define LINE_NUM 4
#define RATE_AUTO 0xffff

/* SERIAL_CFG_NX64 = 1：模块配置用 N×64 协议；= 0：用默认速率档位协议
 * 置 1 时会同时定义 CFG_MENU_NX64，界面输入改为 N 值
 */
#define SERIAL_CFG_NX64 0

#if SERIAL_CFG_NX64
#define CFG_MENU_NX64 1
#endif

/* 通道开关 */
enum
{
	DISABLE=0,
	ENABLE ,
};

/* 线路制式 */
enum
{
	SHDSL_FTM_ZW = 0x00,
	SHDSL_FTM_PW = 0x01,
	SHDSL_FTM_HF = 0x02,
	SHDSL_FTM_DYW = 0x03,
	SHDSL_FTM_JGW = 0x04,
	SHDSL_FTM_INVALID
};

/* 线路主从模式 */
enum
{
	CO_MODE= 0,
	CPE_MODE,
	AUTO_MODE,	// 自适应，FPGA 侧暂未实现，接口先保留
};

/* 链路状态 */
enum
{
	LINK_BREAK= 0,
	LINK_CONNECTED,
	LINK_TRAIN,
	LINK_FAULT,
	LINK_STATUS_MAX
};

/* 统计时长 */
struct timer_t
{
	unsigned short ucHour;
	unsigned short ucminute;
	unsigned short seconds;
	unsigned short millisecond;
	unsigned short uwday;
};

/* 单路通道数据 */
typedef struct
{
	// 线路参数
	unsigned short uwchan;
	unsigned short uwrate;
	unsigned short uwmode;
	unsigned short uwftm;
	unsigned short uwchan_en;
	// 链路状态
	unsigned short uwlink_state;
	int iadapt_rate;
	int iadapt_mode;
	unsigned int dwtimetick;

	// 误码统计结果
	float ibiterr;
	unsigned int dwbert_sync_cnts;
	unsigned int  dwbert_sync_status;
	unsigned long long dwbiterrsum;// 误码总比特数
	unsigned long long dwbitsum;
	unsigned int dwbert_second_cnts;
	struct timer_t runtimer;

}line_t;

/* 参数下发用的精简结构 */
typedef struct _line_param
{
	unsigned short uwchan;
	unsigned short uwrate;
	unsigned short uwmode;
	unsigned short uwftm;
	unsigned short uwchan_en;

}line_param_t;

/* 线路制式参数：显示名 + 速率规则 */
typedef struct
{
	const char *pstrName;       // 显示名
	unsigned int dwRateMax;     // 手动设置允许的最大速率（kbps），0xffff 表示不限
	unsigned char ucAllowAuto;  // 是否允许选自适应速率
	unsigned int dwRateFixFrom; // 切换制式时，当前速率等于此值则改成 dwRateFixTo
	unsigned int dwRateFixTo;
} menu_ftm_t;

/* 主从模式参数：显示名 + 是否可用 */
typedef struct
{
	const char *pstrName;
	unsigned char ucSupported;  // 0 表示 FPGA 侧未实现
} menu_mode_t;

#define MENU_FTM_NUM 5
#define MENU_MODE_NUM 3

extern const char *pstrLinestate[];
extern const char *pLineRate[];
extern const char *pstr_LineRate[];
extern const unsigned int s_menu_rate_tab[];
extern const unsigned int s_xdsl_rate_tab[];
extern const unsigned int s_xdsl_rate_tab1[];
extern const menu_ftm_t s_menu_ftm[];
extern const menu_mode_t s_menu_mode[];

/* 通道接口 */
void xdsl_init(void);
void xdsl_set_param(line_param_t *param);
void xdsl_status_update(xdsl_status_t *pstatus);
void xdsl_reset_counts(unsigned char uwchan);
line_t * bert_get_line_fd(unsigned short uwchan);

#endif
