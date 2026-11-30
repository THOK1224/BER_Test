/**
 *******************************************************************************
 * @file  logger.c
 * @brief 分级日志，统一从调试串口输出
 *******************************************************************************
 */
#include <stdarg.h>
#include <stdio.h>
#include "logger.h"
#include "drv_uart.h"


static ELOG_LEVEL s_elog_level = LOG_INFO;
static const char *log_type_str[] = {"G994","G991", "G992","XDSL"};
static const char *log_level_str[] = {"debug", "info ", "notic", "warn ", "error",NULL};

#define LOG_BUF_SIZE 650 
static char strbuf[LOG_BUF_SIZE];


void log_set_level(ELOG_LEVEL uclevel)
{
	if(uclevel<=LOG_CLOSED)
	{
		s_elog_level = uclevel;
	}
	
}

/**
 * @brief 按级别过滤后格式化输出到调试串口
 * @param level 日志级别
 * @param type 日志类型，决定输出前缀；TYPE_RAW 原样输出
 * @param fmt 格式串
 */
void dmdsl_log(int level,unsigned int type,const char *fmt, ...)
{
	int iLen=0 ;
	int iret;
	
	va_list ap;
	//char *pstr;
	
	// 参数越界直接丢弃，避免下面按下标取字符串时越界
	if((level < LOG_DEBUG) || (level > LOG_ERROR) || (type > TYPE_NONE))
	{
		return ;
	}
	
	if(s_elog_level > level)
	{
		return ;
	}

	
	if(type==TYPE_RAW)
	{
		// TYPE_RAW 不加前缀
	}
	else if(type==TYPE_NONE)
	{
		iLen = snprintf(strbuf, sizeof(strbuf), "[%s] ",log_level_str[level]);
	}
	else
	{
		iLen = snprintf(strbuf, sizeof(strbuf), "[%s] [%s] ",log_level_str[level], log_type_str[type]);
	}
	if(iLen <0)
		return ;
	
	va_start(ap,fmt);
	iret = vsnprintf(strbuf+iLen,sizeof(strbuf) -iLen,fmt,ap);
	va_end(ap);

	if(iret <0)
		return ;
	iLen = iLen + iret;
	
	if(iLen >LOG_BUF_SIZE)
		iLen = LOG_BUF_SIZE;
	
	//pstr =strbuf;

	for(iret =0;iret<iLen; iret++)
	{
		log_dbg_out(strbuf[iret]);
	}

	if(type!=TYPE_RAW)
	{
		log_dbg_out('\r');
		log_dbg_out('\n');
	}
}

