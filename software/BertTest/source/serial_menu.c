/**
 *******************************************************************************
 * @file  serial_menu.c
 * @brief PC 串口全屏菜单：绘制四路通道状态，按键修改参数
 * 说明: 用 ANSI 控制码做光标定位和颜色；常开编译，上电后由 serial_menu_init() 注册到 PC 串口
 *******************************************************************************
 */
#include <stdio.h>
#include <stdarg.h> 
#include <stdlib.h>

#include "serial_menu.h"
#include "re_snprintf.h"
#include "xdsl_string.h"
#include "drv_uart.h"
#include "drv_fpga.h"
#include "drv_timer.h"

/* 表长必须和枚举对齐：改表忘了改枚举时这里直接编译报错 */
_Static_assert(MENU_FTM_NUM == SHDSL_FTM_INVALID, "MENU_FTM_NUM != SHDSL_FTM_INVALID");
_Static_assert(MENU_MODE_NUM == (AUTO_MODE + 1), "MENU_MODE_NUM != AUTO_MODE + 1");

#if !defined(HAVE_SNPRINTF) || !defined(HAVE_VSNPRINTF)
#define vsnprintf re_vsnprintf
#define snprintf  re_snprintf
#endif

#define START_TIME 5 //5s
#define BACKCOLOR	0x40 //背景色
#define FRONTCOLOR	0x30 //字体颜色
#define MENU_DEBUG_TOOL	0	//调试辅助函数开关（debug_print 等），需要时改为 1

/* ============================================================================
 *
 * 【结构定义区】菜单状态、颜色、屏幕属性、动作枚举、结构体和全局变量
 *
 * ==========================================================================*/
enum
{
	STATUS_SHOW =0,
	SETING_CFG,
};
enum
{
	BLACK =0,//黑色
	RED,	//红色
	GREEN,	//绿色
	YELLOW,	//黄色
	BLUE,	//蓝色
	PURPLE,//紫色
	BGREEN,//深绿色
	WHITE,//白色
};
enum
{
	SCREEN_CLEAR =0,//清屏
	SCREEN_CURSOR_ON ,//显示光标
	SCREEN_CURSOR_OFF ,//隐藏光标
	SCREEN_FLASH,		//设置闪烁
	SCREEN_HIGHLIGHT,//高亮显示
	SCREEN_NORMAL,//取消所有属性
	SCREEN_LINE,
};


/* 菜单按键动作 */
typedef enum
{
	MENU_ACT_NONE = 0,
	MENU_ACT_SEL_UP,
	MENU_ACT_SEL_DOWN,
	MENU_ACT_ENABLE,
	MENU_ACT_FTM,
	MENU_ACT_MODE,
	MENU_ACT_RESET,
	MENU_ACT_RATE,
	MENU_ACT_LOOP,
	MENU_ACT_ENTER,
	MENU_ACT_REFRESH,
}menu_act_t;

struct point_t
{
	unsigned int dwrow;
	unsigned int dwcolum;
};

struct line_menu
{
	struct point_t pt_line;
	struct point_t pt_linestate;
	//struct point_t pt_errbit;// 
	int iactive;
	
};	
struct menu_control
{
	struct line_menu tlineMenu[LINE_NUM];
	
	struct point_t pt_logstart;
	int iLastSeletLine;// 
	int icurrSeletLine;// 
	int ibSetting;//配置模式
	char uchrEsc;//功能键起始标志
	char ufunkey;//功能键键值
	unsigned char ucLoopEnable;
	unsigned int dwuart_dev;
	//自适应需要显示状态，新增
	struct point_t pt_logstart_chx[LINE_NUM];
};	

struct menu_control s_tmenu;
struct point_t s_tcurpos;

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：屏幕、光标与打印辅助
 *
 * ==========================================================================*/
static void screen_set_curpoint(struct point_t *pos);
static void screen_setfrontcolor(int color);
static void screen_set_attr(int iactive);

#ifdef CFG_MENU_NX64
static unsigned int my_atoi(unsigned char *pucbuff)
{
	unsigned int dwvalue=0;
	unsigned int i =0;
	//unsigned int dwtmp;
	
	while(pucbuff[i])
	{
		
		dwvalue =  dwvalue * 10;
		dwvalue += (pucbuff[i] -'0');
		i++;
	
}

	return dwvalue;

}
#endif

#if MENU_DEBUG_TOOL
static void debug_print(const char *fmt, ...)
{
	int iLen =0;
	char strbuf[100];
	va_list ap;

	va_start(ap,fmt);
	iLen = vsnprintf(strbuf,sizeof(strbuf),fmt,ap);
	va_end(ap);

	uart_write_nbytes(s_tmenu.dwuart_dev,(const unsigned char *)strbuf,iLen);	
}
 
#endif

static void serial_print(const char *fmt, ...)
{
	int iLen =0;
	char strbuf[100];
	va_list ap;

	va_start(ap,fmt);
	iLen = vsnprintf(strbuf,sizeof(strbuf),fmt,ap);
	va_end(ap);

	uart_write_nbytes(s_tmenu.dwuart_dev,(const unsigned char *)strbuf,iLen);	
}


static void screen_print(const char *fmt, ...)
{
	int iLen =0;
	int i;
	char strbuf[400];
	va_list ap;

	va_start(ap,fmt);
	iLen += vsnprintf(strbuf,sizeof(strbuf),fmt,ap);
	va_end(ap);

	for(i=0;i<iLen;i++)
	{
		
		if('\n' ==strbuf[i])
		{
			s_tcurpos.dwrow++;
			s_tcurpos.dwcolum =0;
		}
		else if('\t' ==strbuf[i])
		{
			s_tcurpos.dwcolum = s_tcurpos.dwcolum+4;
			
		}
		else if('\r' ==strbuf[i])
		{
			//for serial crt not change
		}
		else
		{
			s_tcurpos.dwcolum++;
		}
		uart_write_byte(s_tmenu.dwuart_dev,strbuf[i]);	
	}

}
static void screen_log(const char *fmt, ...)
{

	char strbuf[100];
	va_list ap;

	screen_set_curpoint(&s_tmenu.pt_logstart);
	screen_setfrontcolor(YELLOW);
	screen_set_attr(SCREEN_LINE);
	screen_set_attr(SCREEN_HIGHLIGHT);
	va_start(ap,fmt);
	vsnprintf(strbuf,sizeof(strbuf),fmt,ap);
	va_end(ap);
	strbuf[99]=0;
	screen_print("%s",strbuf);
	screen_set_attr(SCREEN_NORMAL);
}

static void screen_set_attr(int iactive) 
{
	switch(iactive)
	{
		case SCREEN_CLEAR:
			 serial_print("\x1b[2J");
			 break;
		case SCREEN_CURSOR_ON:
			serial_print("\x1b[?25h"); 
			break;
		case SCREEN_CURSOR_OFF:
			serial_print("\x1b[?25l");
			break;
		case SCREEN_FLASH: 
			serial_print("\x1b[5m");
			break;
		case SCREEN_HIGHLIGHT: 
			serial_print("\x1b[1m");
			break;			
		case SCREEN_NORMAL: 
			serial_print("\x1b[0m");
			break;
		case SCREEN_LINE:
			serial_print("\x1b[K");
			break;
		default:
			serial_print("\x1b[0m");
			break;
	}
	
}
static void screen_set_cursorxy(int x,int y)
{
	serial_print("\x1b[%d;%dH",y,x);
}

static void screen_setblackcolor(int color)
{
	serial_print("\x1b[%xm",color +BACKCOLOR); 

}

static void screen_setfrontcolor(int color)
{
	serial_print("\x1b[%xm",color+FRONTCOLOR); 
}
static void screen_reset(void)
{
	s_tcurpos.dwrow =0;
	s_tcurpos.dwcolum =0;
	screen_setblackcolor(BLACK);
	screen_setfrontcolor(WHITE);
}
static void screen_get_curpoint(struct point_t *pos)
{
	pos->dwrow = s_tcurpos.dwrow;
	pos->dwcolum = s_tcurpos.dwcolum;
	
}
static void screen_set_curpoint(struct point_t *pos)
{
	int irow;
	int icolum;
	struct point_t curpt;

	screen_get_curpoint(&curpt);
	
	irow = curpt.dwrow - pos->dwrow;
	if(irow>0)
	{
		serial_print("\x1b[%dA",irow); //光标上移irow行
	}
	else if(irow ==0)
	{
	}
	else
	{
		serial_print("\x1b[%dB",abs(irow));//光标下移irow行
	}
	
	
	icolum = curpt.dwcolum - pos->dwcolum;
	
	if(icolum>0)
	{
		serial_print("\x1b[%dD",icolum);//光标左移icolum列

	}
	else if(icolum ==0)
	{
	}
	else
	{
		serial_print("\x1b[%dC",abs(icolum));//光标右移icolum列

	}
	
	s_tcurpos.dwrow = pos->dwrow;
	s_tcurpos.dwcolum =pos->dwcolum;
	
}


/* ============================================================================
 *
 * 【第 2 层】界面绘制区：通道行、主菜单、启动画面
 *
 * ==========================================================================*/
static void line_print(const line_t *pline,int iactive)
{
	
	if(iactive)
	{
		screen_set_curpoint(&s_tmenu.tlineMenu[pline->uwchan].pt_line);//
		screen_setfrontcolor(RED);
		screen_set_attr(SCREEN_LINE);
		screen_set_attr(SCREEN_HIGHLIGHT);
		//screen_set_attr(SCREEN_FLASH);
		s_tmenu.tlineMenu[pline->uwchan].iactive =1;
		screen_print("=>chan%2d",pline->uwchan);	
	}
	else 
	{
		if(0==s_tmenu.tlineMenu[pline->uwchan].iactive)
			return ;
		screen_set_curpoint(&s_tmenu.tlineMenu[pline->uwchan].pt_line);//
		screen_set_attr(SCREEN_NORMAL);
		screen_set_attr(SCREEN_LINE);
		screen_set_attr(SCREEN_HIGHLIGHT);
		s_tmenu.tlineMenu[pline->uwchan].iactive =0;
		screen_print("  chan%2d",pline->uwchan);	
	}
	
	screen_print("%8s",pline->uwchan_en?"开启":"关闭");
	
	screen_print("%8s",s_menu_ftm[pline->uwftm].pstrName);	
	if(RATE_AUTO==pline->uwrate)
	{screen_print("%12s","自适应");}
	else
	{screen_print("%10d k",pline->uwrate);}
	
	screen_print("%11s",s_menu_mode[pline->uwmode].pstrName);
		
	screen_print("%13s",pstrLinestate[pline->uwlink_state]);

	screen_print("%10u",pline->dwbert_sync_cnts);		
	screen_print("        %6f %%",pline->ibiterr);
	screen_print("    %2u:%2u:%2u",pline->runtimer.ucHour,pline->runtimer.ucminute,pline->runtimer.seconds);
	screen_print("%20llu\r\n",pline->dwbiterrsum);
	screen_set_attr(SCREEN_NORMAL);
}


#if MENU_DEBUG_TOOL
static void menu_loopback_show(void)
{
	static unsigned char ucstate =0;
	if(s_tmenu.ucLoopEnable && (STATUS_SHOW==s_tmenu.ibSetting))
	{
		ucstate++;
		if(ucstate>5)
			ucstate =0;
		switch(ucstate)
		{
			case 0:
				screen_log("loopback testting ......         \r\n");
				break;
			case 1:
			case 5:
				screen_log("   loopback testting ......      \r\n");
				break;
			case 2:
			case 4:
				screen_log("      loopback testting ......   \r\n");
				break;
			case 3:
				screen_log("         loopback testting ......\r\n");
				break;
			default:
				break;
		}
		
	}
}
#endif

static void Mainmenu_print(void)
{
	int i;
	unsigned char ucboard_type;
	const char *pboard_info;
	const line_t *ptline;
	
	ucboard_type = fpga_get_version();
	if(0x44==ucboard_type)
	{
		pboard_info = "tester_4×4";
	}
	else if(0x42==ucboard_type)
	{
		pboard_info = "tester_4×2";
	}
	else if(0x41==ucboard_type)
	{
		pboard_info = "tester_4×1";
	}
	else
	{
		pboard_info = "tester_unkown";
	}
	screen_set_attr(SCREEN_CLEAR);
	screen_set_attr(SCREEN_NORMAL);
	screen_set_attr(SCREEN_CURSOR_OFF);
	screen_set_attr(SCREEN_HIGHLIGHT);
	screen_set_cursorxy(0,2);
	screen_reset();
	screen_print("\r\n");
	#ifdef CFG_MENU_NX64
	screen_print("========================================================================================================================\r\n");
	screen_print("|                                                  %s ",pboard_info);
	screen_print("使用说明                                                  |\r\n");
	screen_print("|  ↓ or ↑    : 选择通道                                                                                                 |\r\n");
	screen_print("|      E     : 通道使能                                                                                                 |\r\n");
	screen_print("|      T     : 工作模式(战网、专网、HF、地域网、机骨网)                                                                 |\r\n");
	screen_print("|      C     : 线路模式(主、从、自动)                                                                                   |\r\n");	
	screen_print("|     0~255  : 速率(N X 64 Kbps, N=1~394,auto rate(N>394)                                                               |\r\n");
	screen_print("|      R     : 清空统计计数                                                                                             |\r\n");
	screen_print("|      L     : 环回测试, chan0<---->chan1;  chan2<---->chan3                                                            |\r\n");
	screen_print("|      M     : 返回菜单                                                                                                 |\r\n");
	screen_print("|      H     : 刷新菜单                                                                                                 |\r\n");
	screen_print("|     回车   : 退出设置                                                                                                 |\r\n");	
	screen_print("|                                                                                                                       |\r\n");
	screen_print("=========================================================================================================================\r\n\r\n");
	screen_print("    通道    使能   链接模式    速率    线路模式     线路状态    失步次数       误码率       统计时长              误码总计\r\n\r\n");
	#else
	screen_print("========================================================================================================================\r\n");
	screen_print("|                                                  %s ",pboard_info);
	screen_print("使用说明                                                  |\r\n");
	screen_print("|  ↓ or ↑    : 选择通道                                                                                                 |\r\n");
	screen_print("|      E     : 通道使能                                                                                                 |\r\n");
	screen_print("|      T     : 工作模式(战网、专网、HF、地域网、机骨网)                                                                 |\r\n");
	screen_print("|      C     : 线路模式(主、从、自动)                                                                                   |\r\n");	
	screen_print("|   0~9,X~Z  : 速率(128k 256k 512k 1024k 2048k 4096k 8192k 320k 10240k 16384k 20480k 25216k 自适应)                     |\r\n");
	screen_print("|      R     : 清空统计计数                                                                                             |\r\n");
	screen_print("|      L     : 环回测试, chan0<---->chan1;  chan2<---->chan3                                                            |\r\n");
	screen_print("|      M     : 返回菜单                                                                                                 |\r\n");
	screen_print("|      H     : 刷新菜单                                                                                                 |\r\n");
	screen_print("|     回车   : 退出设置                                                                                                 |\r\n");	
	screen_print("|                                                                                                                       |\r\n");
	screen_print("=========================================================================================================================\r\n\r\n");
	screen_print("    通道    使能   链接模式    速率    线路模式     线路状态    失步次数       误码率       统计时长              误码总计\r\n\r\n");
	#endif
	for(i=0;i<LINE_NUM;i++)
	{
		ptline = bert_get_line_fd(i);
		screen_get_curpoint(&s_tmenu.tlineMenu[i].pt_line);//获取线路起始位置
		screen_print("  chan%2d",i);
		
		screen_print("%8s",ptline->uwchan_en?"开启":"关闭");
		
		screen_print("%8s",s_menu_ftm[ptline->uwftm].pstrName);
		
		if(RATE_AUTO==ptline->uwrate)
		{screen_print("%12s","自适应");}
		else
		{screen_print("%10d k",ptline->uwrate);}
	
		screen_print("%11s",s_menu_mode[ptline->uwmode].pstrName);
		
		screen_get_curpoint(&s_tmenu.tlineMenu[i].pt_linestate);
		
		if(LINK_CONNECTED==ptline->uwlink_state)
		{
			screen_setfrontcolor(GREEN);				
		}
		else if(LINK_TRAIN ==ptline->uwlink_state)
		{
			screen_setfrontcolor(PURPLE);				
		}
		else
		{
			screen_setfrontcolor(RED);
		}

		screen_print("%13s",pstrLinestate[ptline->uwlink_state]);
		screen_set_attr(SCREEN_NORMAL);
		screen_set_attr(SCREEN_HIGHLIGHT);

		if(0==ptline->dwbert_sync_status)
		{
			
			screen_print("%10s","失步中");
		}
		else
		{
			screen_print("%10u",ptline->dwbert_sync_cnts);
		}
		screen_print("        %6f %%",ptline->ibiterr);
		screen_print("    %2u:%2u:%2u",ptline->runtimer.ucHour,\
						ptline->runtimer.ucminute,\
						ptline->runtimer.seconds);
		screen_print("% 20llu      \r\n\r\n",ptline->dwbiterrsum);
		s_tmenu.tlineMenu[i].iactive =0;
	}
	screen_print("\r\n");
	screen_print("=========================================================================================================================\r\n");
	screen_print("\r\n");
	screen_get_curpoint(&s_tmenu.pt_logstart);	
	s_tmenu.icurrSeletLine =0;
	s_tmenu.iLastSeletLine =0;
	s_tmenu.uchrEsc = 0;
	s_tmenu.ufunkey = 0;
	s_tmenu.ibSetting = STATUS_SHOW;
	screen_set_attr(SCREEN_NORMAL);
	screen_set_attr(SCREEN_CURSOR_OFF);
	for(i =0;i<LINE_NUM;i++)
	{
		s_tmenu.pt_logstart_chx[i].dwrow = s_tmenu.pt_logstart.dwrow + i+1;
		s_tmenu.pt_logstart_chx[i].dwcolum = s_tmenu.pt_logstart.dwcolum;
		line_adapt_status_print(i);
	}
	
	
}

static void menu_Logo(void)
{
	struct point_t tbegin;
	unsigned int dwtime=START_TIME;
	static unsigned int dwTimelast=0;
	static unsigned int dwTimeNow=0;
	unsigned int dwtimediff;
	
	screen_set_attr(SCREEN_CLEAR);
	screen_set_attr(SCREEN_NORMAL);
	screen_set_attr(SCREEN_CURSOR_OFF);
	screen_set_attr(SCREEN_HIGHLIGHT);
	screen_set_cursorxy(0,10);
	screen_reset();
	screen_print("\r\n");
	screen_get_curpoint(&tbegin);
	dwTimelast = get_timestamp();
	while(dwtime>0)// 4s
	{
		dwTimeNow = get_timestamp();
		dwtimediff= (dwTimeNow -dwTimelast);

		if(dwtimediff>1000)//1s tick
		{
			screen_set_curpoint(&tbegin);
			screen_setfrontcolor(YELLOW);
			screen_set_attr(SCREEN_HIGHLIGHT);
			screen_print("             Wait for dmdsl board start %u",dwtime);
			screen_set_attr(SCREEN_NORMAL);
			dwtime--;
			dwTimelast = get_timestamp();
		}
		
	}

}
static void menu_start(void)
{
	Mainmenu_print();
}

/* ============================================================================
 *
 * 【第 3 层】按键解析区：把收到的字节转换成菜单动作
 *
 * ==========================================================================*/
#ifdef CFG_MENU_NX64
static unsigned char ucchar_buff[4];// NX64 菜单的输入缓存
static unsigned char ucnum =0;       // 已输入的位数
#endif

/**
 * @brief 把串口收到的字节转换成菜单动作
 * @param uchr 收到的字节
 * @return 菜单动作 MENU_ACT_*
 * @note 方向键是 1b 5b 41/42 三个字节，前两个字节先在 s_tmenu 里缓存
 */
static menu_act_t _menu_key_to_action(unsigned char uchr)
{
	menu_act_t eact = MENU_ACT_NONE;

	if(0x1b == uchr)
	{
		s_tmenu.uchrEsc = 0x1b;
		s_tmenu.ufunkey = 0;
		return MENU_ACT_NONE;
	}

	if(0x5b == uchr)
	{
		s_tmenu.ufunkey = 0x5b;
		return MENU_ACT_NONE;
	}

	if((0x41 == uchr) || (0x42 == uchr))
	{
		if((0x1b == s_tmenu.uchrEsc) && (0x5b == s_tmenu.ufunkey))
		{
			eact = (0x41 == uchr) ? MENU_ACT_SEL_UP : MENU_ACT_SEL_DOWN;
		}
		s_tmenu.uchrEsc = 0;
		s_tmenu.ufunkey = 0;
		return eact;
	}

	s_tmenu.uchrEsc = 0;
	s_tmenu.ufunkey = 0;

	switch(uchr)
	{
		case 'E': case 'e':
			eact = MENU_ACT_ENABLE;
			break;
		case 'T': case 't':
			eact = MENU_ACT_FTM;
			break;
		case 'C': case 'c':
			eact = MENU_ACT_MODE;
			break;
		case 'R': case 'r':
			eact = MENU_ACT_RESET;
			break;
		case 'L': case 'l':
			eact = MENU_ACT_LOOP;
			break;
		case '\r':
			eact = MENU_ACT_ENTER;
			break;
		case 'H': case 'h':
			eact = MENU_ACT_REFRESH;
			break;
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
#ifndef CFG_MENU_NX64
		case 'X': case 'Y': case 'Z':
		case 'x': case 'y': case 'z':
#endif
			eact = MENU_ACT_RATE;
			break;
		default:
			eact = MENU_ACT_NONE;
			break;
	}
	return eact;
}

/* ============================================================================
 *
 * 【第 4 层】按键功能函数区：每个菜单动作对应一个处理函数
 *
 * ==========================================================================*/
/**
 * @brief H 键：重绘主菜单
 */
static void _menu_refresh(void)
{
	menu_start();
}

/**
 * @brief 把通道当前的参数取出来，供菜单修改
 * @param pparam 参数副本
 * @param ptline 通道数据
 */
static void _menu_get_param(line_param_t *pparam,const line_t *ptline)
{
	pparam->uwchan    = ptline->uwchan;
	pparam->uwrate    = ptline->uwrate;
	pparam->uwmode    = ptline->uwmode;
	pparam->uwftm     = ptline->uwftm;
	pparam->uwchan_en = ptline->uwchan_en;
}

/**
 * @brief 上/下键：切换当前选中的通道
 * @param ucUp 1 上移，0 下移
 */
static void _menu_select_channel(unsigned char ucUp)
{
	const line_t *ptline;

	s_tmenu.iLastSeletLine = s_tmenu.icurrSeletLine;
	if(ucUp)
	{
		if(s_tmenu.icurrSeletLine > 0)
		{
			s_tmenu.icurrSeletLine--;
		}
		else
		{
			s_tmenu.icurrSeletLine = LINE_NUM - 1;
		}
	}
	else
	{
		if(s_tmenu.icurrSeletLine < (LINE_NUM - 1))
		{
			s_tmenu.icurrSeletLine++;
		}
		else
		{
			s_tmenu.icurrSeletLine = 0;
		}
	}

	s_tmenu.ibSetting = SETING_CFG;
	ptline = bert_get_line_fd(s_tmenu.iLastSeletLine);
	line_print(ptline,0);
	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	line_print(ptline,1);
}

/**
 * @brief E 键：切换通道使能
 */
static void _menu_toggle_enable(void)
{
	const line_t *ptline;
	line_param_t tparam;

	if(SETING_CFG != s_tmenu.ibSetting)
	{
		return ;
	}

	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	_menu_get_param(&tparam,ptline);
	tparam.uwchan_en = ptline->uwchan_en ? 0 : 1;

	xdsl_set_param(&tparam);
	line_print(ptline,1);
}

/**
 * @brief T 键：切换线路制式，并按新制式修正速率
 */
static void _menu_cycle_ftm(void)
{
	const line_t *ptline;
	line_param_t tparam;

	if(SETING_CFG != s_tmenu.ibSetting)
	{
		return ;
	}

	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	_menu_get_param(&tparam,ptline);

	tparam.uwftm++;
	if(tparam.uwftm >= MENU_FTM_NUM)// 表长度决定回绕点
	{
		tparam.uwftm = SHDSL_FTM_ZW;
	}

	// 先按表做定点修正，再按该制式的速率上限压一次
	if((0 != s_menu_ftm[tparam.uwftm].dwRateFixFrom) &&
	   (tparam.uwrate == s_menu_ftm[tparam.uwftm].dwRateFixFrom))
	{
		tparam.uwrate = s_menu_ftm[tparam.uwftm].dwRateFixTo;
	}
	if(tparam.uwrate > s_menu_ftm[tparam.uwftm].dwRateMax)
	{
		tparam.uwrate = s_menu_ftm[tparam.uwftm].dwRateMax;
	}

	xdsl_set_param(&tparam);
	line_print(ptline,1);
}

/**
 * @brief C 键：切换主/从模式
 * @note 自适应模式（AUTO_MODE）FPGA 侧还没实现，选中后下发的是无效值，
 *       等 FPGA 支持后再放开，这里先给出提示
 */
static void _menu_cycle_mode(void)
{
	const line_t *ptline;
	line_param_t tparam;

	if(SETING_CFG != s_tmenu.ibSetting)
	{
		return ;
	}

	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	_menu_get_param(&tparam,ptline);

	tparam.uwmode++;
	if(tparam.uwmode >= MENU_MODE_NUM)// 表长度决定回绕点
	{
		tparam.uwmode = CO_MODE;
	}
	else if(0 == s_menu_mode[tparam.uwmode].ucSupported)
	{
		screen_log("notic: %s not supported yet!\r\n",s_menu_mode[tparam.uwmode].pstrName);
	}

	xdsl_set_param(&tparam);
	line_print(ptline,1);
}

/**
 * @brief R 键：清零误码计数，设置模式下只清当前通道，否则清全部
 */
static void _menu_reset_counters(void)
{
	unsigned short i;
	const line_t *ptline;

	if(SETING_CFG == s_tmenu.ibSetting)
	{
		xdsl_reset_counts(s_tmenu.icurrSeletLine);
		ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
		line_print(ptline,1);
		screen_log("chan %d reset bit error cnt!\r\n",s_tmenu.icurrSeletLine);
	}
	else
	{
		for(i = 0;i < LINE_NUM;i++)
		{
			xdsl_reset_counts(i);
		}
		screen_log("reset all channel bit error cnt!\r\n");
	}
}

/**
 * @brief 数字键：设置速率
 * @param uchr 数字键字符，非 NX64 模式下还有 X~Z/x~z
 * @note 速率上限和是否允许自适应都查制式表；战网不限速率，后续要限制改表即可
 */
static void _menu_set_rate(unsigned char uchr)
{
#ifndef CFG_MENU_NX64
	unsigned char ucindex;
#endif
	unsigned int ispeed;
	const line_t *ptline;
	line_param_t tparam;

	if(SETING_CFG != s_tmenu.ibSetting)
	{
		return ;
	}

#ifndef CFG_MENU_NX64
	if(('0' <= uchr) && ('9' >= uchr))
	{
		ucindex = uchr - '0';
	}
	else if(('X' <= uchr) && ('Z' >= uchr))
	{
		ucindex = uchr - 'X' + 10;
	}
	else
	{
		ucindex = uchr - 'x' + 10;
	}
	ispeed = s_menu_rate_tab[ucindex];
#else
	ucchar_buff[ucnum] = uchr;
	ucnum++;
	if(ucnum < 3)
	{
		return ;
	}
	ucchar_buff[ucnum] = 0;
	ispeed = my_atoi(ucchar_buff);
	if(ispeed > 394)
	{
		ispeed = RATE_AUTO;
	}
	else
	{
		ispeed = ispeed * 64;
	}
	ucnum = 0;
#endif

	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	_menu_get_param(&tparam,ptline);

	if(ispeed)
	{
		if((RATE_AUTO == ispeed) && s_menu_ftm[tparam.uwftm].ucAllowAuto)
		{
			tparam.uwrate = ispeed;
		}
		else if(ispeed <= s_menu_ftm[tparam.uwftm].dwRateMax)
		{
			tparam.uwrate = ispeed;
		}

		xdsl_set_param(&tparam);
		line_print(ptline,1);
	}
}

/**
 * @brief L 键：开关环回测试提示（实际环回控制还没接）
 */
static void _menu_toggle_loopback(void)
{
	if(SETING_CFG != s_tmenu.ibSetting)
	{
		s_tmenu.ucLoopEnable = s_tmenu.ucLoopEnable ? DISABLE : ENABLE;
		screen_log("%s line loopback test!\r\n",s_tmenu.ucLoopEnable ? "open" : "close");
	}
}

/**
 * @brief 回车键：退出设置模式并重绘菜单
 */
static void _menu_enter_setting(void)
{
#ifdef CFG_MENU_NX64
	unsigned int ispeed = 0;
	const line_t *ptline;
	line_param_t tparam;
#endif

	if(SETING_CFG != s_tmenu.ibSetting)
	{
		return ;
	}

#ifdef CFG_MENU_NX64
	if(ucnum >= 1)
	{
		ucchar_buff[ucnum] = 0;
		ispeed = my_atoi(ucchar_buff);
		ispeed = ispeed * 64;
		ucnum = 0;
	}

	ptline = bert_get_line_fd(s_tmenu.icurrSeletLine);
	_menu_get_param(&tparam,ptline);

	if(ispeed)
	{
		if(SHDSL_FTM_ZW == tparam.uwftm)
		{
			tparam.uwrate = ispeed;
		}
		else if(SHDSL_FTM_HF == tparam.uwftm)
		{
			if((ispeed == 2048) || (ispeed == 320))
			{
				tparam.uwrate = ispeed;
			}
		}
		else
		{
			if(ispeed <= 2048)
			{
				tparam.uwrate = ispeed;
			}
		}
		xdsl_set_param(&tparam);
		line_print(ptline,1);
	}
#endif

	s_tmenu.ibSetting = STATUS_SHOW;
	_menu_refresh();
}

/* ============================================================================
 *
 * 【第 5 层】按键分发与对外接口区
 *
 * ==========================================================================*/
/**
 * @brief 菜单按键分发：先转成动作，再分派给对应的功能函数
 */
static void SerialMenu_Proc(void *parg,const unsigned char uchr)
{
	menu_act_t eact;

	(void)parg;
	eact = _menu_key_to_action(uchr);

#ifdef CFG_MENU_NX64
	// 非数字键要清掉 NX64 的输入缓存
	if(MENU_ACT_RATE != eact)
	{
		ucnum = 0;
	}
#endif

	switch(eact)
	{
		case MENU_ACT_SEL_UP:
			_menu_select_channel(1);
			break;
		case MENU_ACT_SEL_DOWN:
			_menu_select_channel(0);
			break;
		case MENU_ACT_ENABLE:
			_menu_toggle_enable();
			break;
		case MENU_ACT_FTM:
			_menu_cycle_ftm();
			break;
		case MENU_ACT_MODE:
			_menu_cycle_mode();
			break;
		case MENU_ACT_RESET:
			_menu_reset_counters();
			break;
		case MENU_ACT_RATE:
			_menu_set_rate(uchr);
			break;
		case MENU_ACT_LOOP:
			_menu_toggle_loopback();
			break;
		case MENU_ACT_ENTER:
			_menu_enter_setting();
			break;
		case MENU_ACT_REFRESH:
			_menu_refresh();
			break;
		default:
			break;
	}
}

/**
 * @brief 打印某路通道的自适应速率/模式提示
 * @param uwchan 通道号
 */
 void line_adapt_status_print(unsigned short uwchan)
{
	unsigned int dwchan;
	const line_t *pline;
	
	pline = bert_get_line_fd(uwchan);
	
	if(pline->uwchan>=4)
	{dwchan = pline->uwchan -4;}
	else
	{dwchan = pline->uwchan;}

	if((RATE_AUTO==pline->uwrate) || (AUTO_MODE==pline->uwmode))
	{
		screen_set_curpoint(&s_tmenu.pt_logstart_chx[dwchan]);
		screen_setfrontcolor(YELLOW);
		screen_set_attr(SCREEN_LINE);
		screen_set_attr(SCREEN_HIGHLIGHT);
		if((RATE_AUTO==pline->uwrate) &&(AUTO_MODE==pline->uwmode))
		{screen_print("notic: -->chan %d adapt rate %d Kbps,mode: %s!\r\n",pline->uwchan,pline->iadapt_rate,pline->iadapt_mode?"CPE":"CO");}
		else if(RATE_AUTO==pline->uwrate)
		{
			screen_print("notic: -->chan %d adapt rate %d Kbps!\r\n",pline->uwchan,pline->iadapt_rate);
		}
		else if(AUTO_MODE==pline->uwmode)
		{
			screen_print("notic: -->chan %d adapt mode: %s!\r\n",pline->uwchan,pline->iadapt_mode?"CPE":"CO");
		}
		
	}
	
	screen_set_attr(SCREEN_NORMAL);
}
/**
 * @brief 增量刷新某路通道的状态列
 * @param uwchan 通道号
 */
void menu_line_update(unsigned short uwchan)
{
	const line_t *pline;
	
	pline = bert_get_line_fd(uwchan);
	
	if(STATUS_SHOW==s_tmenu.ibSetting)
	{
		screen_set_curpoint(&s_tmenu.tlineMenu[pline->uwchan].pt_linestate);
		screen_set_attr(SCREEN_HIGHLIGHT);
		if(LINK_CONNECTED==pline->uwlink_state)
		{
			screen_setfrontcolor(GREEN);				
		}
		else if(LINK_TRAIN ==pline->uwlink_state)
		{
			screen_setfrontcolor(YELLOW);				
		}
		else
		{
			screen_setfrontcolor(RED);
		}

		screen_print("%13s",pstrLinestate[pline->uwlink_state]);
		screen_set_attr(SCREEN_NORMAL);
		screen_set_attr(SCREEN_HIGHLIGHT);
		if(0==pline->dwbert_sync_status)
		{
			
			screen_print("%10s","失步中");
		}
		else
		{
			screen_print("%10u",pline->dwbert_sync_cnts);
		}		
		screen_print("        %6f %%",pline->ibiterr);
		screen_print("    %2u:%2u:%2u",pline->runtimer.ucHour,pline->runtimer.ucminute,pline->runtimer.seconds);
		screen_print("%20llu      \r\n",pline->dwbiterrsum);
		screen_set_attr(SCREEN_NORMAL);
		
	}
}
 void serial_menu_init(void)
{
	s_tmenu.dwuart_dev = UARTDEV_PC;
	drv_uart_register(s_tmenu.dwuart_dev,SerialMenu_Proc,0,0);
	menu_Logo();
	menu_start();
}


