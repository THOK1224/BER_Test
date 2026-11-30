/**
 *******************************************************************************
 * @file  slip.c
 * @brief SLIP 成帧/解帧，供模块配置串口使用
 * 说明: C0 作帧边界、DB 作转义；1200ms 内没收完一帧自动复位状态机
 *******************************************************************************
 */

#include "drv_uart.h"
#include "slip.h"
#include "drv_fpga.h"
#include "drv_timer.h"
#include "logger.h"
 enum
{
	FSM_IDLE=0,
	FSM_RX_DATA,
	FSM_RX_ESC

};

#define SLIP_ST_TIMEOUT -1
#define SLIP_ST_RXBUFF_FULL -2
#define SLIP_ST_RX_ESC_ERR -3
#define SLIP_ST_UNKOWN_ERR -4
#define SLIP_ST_OK 0
#define SLIP_ST_RX_DONE 1

#define SLIP_FRAME_BEGIN 0xc0
#define SLIP_FRAME_END 0xc0
#define SLIP_FRAME_ESC 0xDB
#define SLIP_FRAME_ESC_DB 0xDD
#define SLIP_FRAME_ESC_C0 0xDC

#define SLIPBUF_MAX_SIZE 100
typedef struct _slip_frame_t 
{	
	unsigned short  uwfsm;
	unsigned short uwRxindex;
	unsigned char payload[SLIPBUF_MAX_SIZE];
	unsigned int dwtimeout;
	void (*pslip_frame_proc_cb)(void *parg,const unsigned char *prxbuff,unsigned int dwlen);
	void (*pslip_upper_poll_cb)(void *parg);
	void *parg;
} tslip_frame;


static struct _slip_frame_t s_tslip[UARTDEV_MAX];


/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：默认回调、帧解析、接收分发、超时检测
 *
 * ==========================================================================*/
/* 未注册时的空回调，避免调用处判空 */
static void slip_frame_proc_dummy(void *parg,const unsigned char *prxbuff,unsigned int dwlen)
{

}

static void slip_upper_poll_dummy(void *parg)
{

}

/**
 * @brief SLIP 状态机：逐字节解析，返回 SLIP_ST_*
 * @param ptslip 解析上下文
 * @param chr 收到的字节
 */
  static int slip_frame_parse (tslip_frame *ptslip,unsigned char chr)
  {
	 int iret = SLIP_ST_OK;
	 
  	 ptslip->dwtimeout = get_timestamp();
	  switch(ptslip->uwfsm)
	  {
		  case FSM_IDLE:
			   if(chr == SLIP_FRAME_BEGIN)
			  {
				  ptslip->uwfsm = FSM_RX_DATA;
				  ptslip->uwRxindex = 0;
			  }
			  break;
		  case FSM_RX_DATA:
				  if(chr == SLIP_FRAME_END)
				  {
					  if(ptslip->uwRxindex >0)
					  {
						 ptslip->uwfsm = FSM_IDLE;  
						 iret = SLIP_ST_RX_DONE;
					  }
				  }
				  else if( chr == SLIP_FRAME_ESC)
				  {
					 ptslip->uwfsm = FSM_RX_ESC;
				  }
				  else
				  {
					  if(ptslip->uwRxindex < SLIPBUF_MAX_SIZE)
					  {
						  ptslip->payload[ptslip->uwRxindex] = chr;
						  ptslip->uwRxindex++;
					  }
					  else
					  {
						  ptslip->uwfsm = FSM_IDLE; // 缓冲满，丢弃本帧
						  iret = SLIP_ST_RXBUFF_FULL;
					  }
				  }
  
			   break;
		  case FSM_RX_ESC:

				  if(ptslip->uwRxindex < SLIPBUF_MAX_SIZE)
				  {
				  	 if(chr == SLIP_FRAME_ESC_DB)
					  {
					  	 ptslip->payload[ptslip->uwRxindex] = 0xDB;
						 ptslip->uwRxindex++;
					 	 ptslip->uwfsm = FSM_RX_DATA;
					  }
					 else if(chr == SLIP_FRAME_ESC_C0)
					  {
					  	 ptslip->payload[ptslip->uwRxindex] = 0xc0;
						 ptslip->uwRxindex++;
					  	 ptslip->uwfsm = FSM_RX_DATA;
					  }
					 else
					 { 
						 ptslip->uwfsm = FSM_IDLE; // 非法转义，丢弃本帧
						 iret = SLIP_ST_RX_ESC_ERR;
					 }
					 
				  }
				  else
				  {
					 ptslip->uwfsm = FSM_IDLE; // 缓冲满，丢弃本帧
					 iret = SLIP_ST_RXBUFF_FULL;
				  }

				break;
  
		   default:
			   ptslip->uwfsm = FSM_IDLE;
			   iret = SLIP_ST_UNKOWN_ERR;
			  break;
	  }

	  return iret;
  }

/**
 * @brief 字节入口：解析完成后把整帧交给上层回调
 */
static void slip_frame_proc(void *parg,unsigned char uchr)
{
	int iret;
	struct _slip_frame_t *pslip = (struct _slip_frame_t *)parg;
	if(pslip)
	{
		iret = slip_frame_parse(pslip,uchr);
		if(SLIP_ST_OK!=iret)
		{
			if(SLIP_ST_RX_DONE==iret)
			{pslip->pslip_frame_proc_cb(pslip->parg,pslip->payload,pslip->uwRxindex);}
			else
			{
				LOG(LOG_ERROR,"slip parse ERR(%d)",iret);
			}
		}
	}
	
}


/**
 * @brief 超时检测并调用上层 poll 回调
 */
static void slip_frame_poll(void *parg)
{
	struct _slip_frame_t *pslip = (struct _slip_frame_t *)parg;
	// 超时未收完一帧则复位状态机
	if(pslip)
	{
		if(FSM_IDLE!=pslip->uwfsm)
		{
			if(sys_time_passed(pslip->dwtimeout)>1200)
			{
				pslip->uwfsm =FSM_IDLE;
				LOG(LOG_ERROR,"slip parse timeout");
			}
		}

		pslip->pslip_upper_poll_cb(pslip->parg);
	}
}

/* ============================================================================
 *
 * 【第 2 层】对外接口区：注册与发送
 *
 * ==========================================================================*/
/**
 * @brief 在某路串口上注册 SLIP 收发
 * @param dwdev 串口编号
 * @param pslip_frame_proc 整帧回调
 * @param pslip_upper_poll 轮询回调
 * @param parg 回调参数
 */
 void slip_register(unsigned int dwdev,slip_frame_proc_cb_t *pslip_frame_proc,pslip_upper_poll_cb_t *pslip_upper_poll,void *parg)
{
	if(dwdev < UARTDEV_MAX)
	{
		s_tslip[dwdev].uwfsm = FSM_IDLE;
		s_tslip[dwdev].dwtimeout = get_timestamp();

		s_tslip[dwdev].pslip_frame_proc_cb = pslip_frame_proc? pslip_frame_proc: slip_frame_proc_dummy;
		s_tslip[dwdev].pslip_upper_poll_cb = pslip_upper_poll? pslip_upper_poll : slip_upper_poll_dummy;
		s_tslip[dwdev].parg = parg;
		drv_uart_register(dwdev,slip_frame_proc,slip_frame_poll,&s_tslip[dwdev]);
	}
	
}

/**
 * @brief 组帧发送，自动转义 C0 和 DB
 * @param dwdev 串口编号
 * @param ptxbuff 待发数据
 * @param dwlen 长度
 */
  void slip_transmit (unsigned int dwdev,unsigned char *ptxbuff,unsigned int dwlen)
 {
 	 unsigned int i;
	 
	 uart_write_byte(dwdev,SLIP_FRAME_BEGIN);
 	 for(i=0;i<dwlen;i++)
 	{
		if(0xC0 == ptxbuff[i])
		{
			uart_write_byte(dwdev,SLIP_FRAME_ESC);
			uart_write_byte(dwdev,SLIP_FRAME_ESC_C0);
		}
		else if(0xDB == ptxbuff[i])
		{
			uart_write_byte(dwdev,SLIP_FRAME_ESC);
			uart_write_byte(dwdev,SLIP_FRAME_ESC_DB);
		}
		else
		{
			uart_write_byte(dwdev,ptxbuff[i]);
		}
 	}
	 uart_write_byte(dwdev,SLIP_FRAME_END);
 }

