/**
 *******************************************************************************
 * @file  drv_fpga.c
 * @brief FPGA 本地总线寄存器读写
 * 说明: 寄存器按 32 位字访问，地址 = 基址 + 寄存器序号 * 4
 *******************************************************************************
 */
#include "alt_types.h"
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>
#include "altera_avalon_pio_regs.h"
#include "system.h"
#include "drv_fpga.h"
#include "drv_uart.h"
#include "drv_timer.h"

/* 写寄存器序号 */
enum
{
	cfg_reg0=0x00, // 通道 0 配置寄存器
	cfg_reg1,	   // 通道 1 配置寄存器
	cfg_reg2,	   // 通道 2 配置寄存器	
	cfg_reg3,	   // 通道 3 配置寄存器	
	reserve0,
	reserve1,
	reserve2,
	reserve3,
	bert_cnts_clr_reg,	// 0x08 统计计数清零
	bert_en_reg = 0x0a,	// 各通道 BERT 使能（0x09 线路选择暂未使用）

	fpga_reg_ver = (0x08+4*7)
};
/* 读寄存器序号 */
enum
{
	bert_sync_st1= 0x00,//同步锁定状态及失步统计计数	
	/* 误码统计 */
	errbit_H_reg1,		//误码总比特数高32位
	errbit_L_reg1, 		//误码总比特数低32位
	bit_cnts_H_reg1,	//传输总比特数高32位
	bit_cnts_L_reg1,	//传输总比特数低32位
	/* 秒级误码统计（ES） */
	sec_bit_cnt1,		//1秒观察窗内传输总比特数
	sec_err_cnt1, 		//1秒观察窗内误码总比特数
	sec_cnt1			//同步期内，秒计数

};
	
#define CHANX_RD_ADDR_OFSSET(CHAN) (CHAN *8)


/* ============================================================================
 *
 * 【第 1 层】对外接口区：FPGA 寄存器读写
 *
 * ==========================================================================*/
/**
 * @brief 读 FPGA 版本/板型（低 8 位）
 */
unsigned char fpga_get_version(void)
{
	unsigned char ucversion;

	ucversion = (IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(fpga_reg_ver<<2))& 0xff);
	return ucversion;
}

/**
 * @brief 读通道配置字
 * @param uwChan 通道号
 * @note 配置字是完整 32 位：[31:28] 主从、[27:24] 制式、[23:16] 速率档位、[15:0] N×64，不能只取低 8 位
 */
unsigned int fpga_get_chan_cfg(unsigned char uwChan)
{
	unsigned int dwlinecfg;
	unsigned int ucreg;

	ucreg = cfg_reg0 + uwChan;	
	dwlinecfg = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(ucreg<<2));
	return dwlinecfg;
}
/**
 * @brief 写通道配置字
 * @param uwChan 通道号
 * @param dwlinecfg 配置字，完整 32 位
 * @note 原形参是 16 位，高 16 位（主从/制式/速率档位）会被截断，这里改成 32 位
 */
void  fpga_set_chan_cfg(unsigned char uwChan,unsigned int dwlinecfg)
{
	
	unsigned char ucreg;
	
	ucreg = cfg_reg0 + uwChan;
	
	IOWR_32DIRECT(FPGA_LOCAL_BUS_BASE,(ucreg<<2), dwlinecfg);
}

/**
 * @brief 读同步期内的秒计数
 * @param uwChan 通道号
 */
unsigned int  fpga_get_chan_second_cnts(unsigned char uwChan)
{
	unsigned int dwlock_st;
	unsigned int dwreg;

	dwreg = sec_cnt1 + CHANX_RD_ADDR_OFSSET(uwChan);	
	dwlock_st = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwlock_st;
	
}

/**
 * @brief 读同步状态：bit31 为同步锁定标志，bit15~0 为失步次数
 * @param uwChan 通道号
 */
unsigned int  fpga_get_chan_sync_status(unsigned char uwChan)
{
	unsigned int dwlock_st;
	unsigned int dwreg;

	dwreg = bert_sync_st1 + CHANX_RD_ADDR_OFSSET(uwChan);	
	dwlock_st = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwlock_st;
	
}


unsigned int  fpga_get_chan_biterr_L(unsigned char uwChan)
{
	unsigned int dwbiterr;
	unsigned int dwreg;

	dwreg = errbit_L_reg1 + CHANX_RD_ADDR_OFSSET(uwChan);	
	dwbiterr = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwbiterr;
	
}

unsigned int  fpga_get_chan_biterr_H(unsigned char uwChan)
{
	unsigned int dwbiterr;
	unsigned int dwreg;

	dwreg = errbit_H_reg1 +CHANX_RD_ADDR_OFSSET(uwChan);
	dwbiterr = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwbiterr;
	
}


unsigned int  fpga_get_chan_bitcnts_L(unsigned char uwChan)
{
	unsigned int dwbiterr;
	unsigned int dwreg;

	dwreg = bit_cnts_L_reg1 + CHANX_RD_ADDR_OFSSET(uwChan);
	dwbiterr = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwbiterr;
	
}

unsigned int  fpga_get_chan_bitcnts_H(unsigned char uwChan)
{
	unsigned int dwbiterr;
	unsigned int dwreg;

	dwreg = bit_cnts_H_reg1 + CHANX_RD_ADDR_OFSSET(uwChan);	
	dwbiterr = IORD_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2)); 
	return dwbiterr;
	
}
/**
 * @brief 清零通道误码计数
 * @param uwChan 通道号，bit0~bit7 对应 chan0~chan7
 */

void  fpga_clr_chan_bert_cnts(unsigned char uwChan)
{
	unsigned int dwreg;
	unsigned int dwvalue =0;
	
	dwreg = bert_cnts_clr_reg;
	dwvalue = 0x01 << uwChan;
	IOWR_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2), dwvalue);
	
	IOWR_32DIRECT(FPGA_LOCAL_BUS_BASE,(dwreg<<2), 0);
}

/**
 * @brief 按通道开关 BERT 测试，线路同步后打开、失步后关闭
 * @param uwChan 通道号
 * @param ucEnable 1 使能，0 关闭
 */
void  fpga_set_chan_bert_en(unsigned char uwChan,unsigned char ucEnable)
{
	static unsigned char s_uc_bert_en_mask = 0;
	unsigned char ucbit;

	if(uwChan >= 4)
	{
		return ;
	}

	// 寄存器是 4 通道位图，软件维护影子值，避免写一个通道把其它通道清掉
	ucbit = 0x01 << uwChan;
	if(ucEnable)
	{
		s_uc_bert_en_mask |= ucbit;
	}
	else
	{
		s_uc_bert_en_mask &= ~ucbit;
	}

	IOWR_32DIRECT(FPGA_LOCAL_BUS_BASE,(bert_en_reg<<2), s_uc_bert_en_mask);
}


/* ============================================================================
 *
 * 【第 2 层】初始化区：板级初始化
 *
 * ==========================================================================*/
/**
 * @brief 板级初始化：定时器 + 串口
 */
void fpga_bsp_init(void)
{
	timer0_init();
	drv_uart_init();
}
