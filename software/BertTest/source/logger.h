/**
 *******************************************************************************
 * @file  logger.h
 * @brief 分级日志接口，输出到调试串口
 *******************************************************************************
 */
#ifndef __LOGGER_H_
#define __LOGGER_H_

#define DEBUG 1

/* 日志级别，值越小越详细 */
typedef enum
{
    LOG_DEBUG=0,        
    LOG_INFO,
    LOG_NOTIC,
    LOG_WARNING,
    LOG_ERROR,
    LOG_CLOSED
}ELOG_LEVEL;

/* 日志类型，决定输出前缀 */
typedef enum
{
	TYPE_G9941=0, 
    TYPE_G9911, 
    TYPE_G9912, 
    TYPE_XDSL,
    TYPE_RAW,
    TYPE_NONE
}ELOG_TYPE;


#ifdef DEBUG

#define SYS_LOG(level,type,format,args...)  dmdsl_log(level,type,format,__FUNCTION__,##args)
#define LOG(level,format,args...)  dmdsl_log(level,TYPE_NONE,format,##args)
#define LOG_PRINTF(format,args...)  dmdsl_log(LOG_ERROR,TYPE_RAW,format,##args)
#define G9941_LOG(level,format,args...)  dmdsl_log(level,TYPE_G9941,format,##args)
#define G9912_LOG(level,format,args...)  dmdsl_log(level,TYPE_G9912,format,##args)
#define G991_LOG(level,format,args...)  dmdsl_log(level,TYPE_G9911,format,##args)
#define XDSL_LOG(level,format,args...)  dmdsl_log(level,TYPE_XDSL,format,##args)

#else
#define LOG(level,format,args...)
#define LOG_PRINTF(format,args...)
#define G9941_LOG(level,format,args...)  
#define G9912_LOG(level,format,args...) 
#define G991_LOG(level,format,args...) 
#define XDSL_LOG(level,format,args...) 


#endif
void log_set_level(ELOG_LEVEL uclevel);
void dmdsl_log(int level,unsigned int type,const char *fmt, ...);


#endif
