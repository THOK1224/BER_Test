/**
 *******************************************************************************
 * @file  drv_fpga.h
 * @brief FPGA 本地总线寄存器读写接口
 *******************************************************************************
 */
#ifndef __DRV_FPGA_H_
#define __DRV_FPGA_H_


void InitArmHard(void);
unsigned char fpga_get_version(void);
unsigned int fpga_get_chan_cfg(unsigned char uwChan);
void  fpga_set_chan_cfg(unsigned char uwChan,unsigned int dwlinecfg);
unsigned int  fpga_get_chan_second_cnts(unsigned char uwChan);
unsigned int  fpga_get_chan_sync_status(unsigned char uwChan);
unsigned int  fpga_get_chan_biterr_H(unsigned char uwChan);
unsigned int  fpga_get_chan_biterr_L(unsigned char uwChan);
unsigned int  fpga_get_chan_bitcnts_H(unsigned char uwChan);
unsigned int  fpga_get_chan_bitcnts_L(unsigned char uwChan);
void  fpga_clr_chan_bert_cnts(unsigned char uwChan);
void  fpga_set_chan_bert_en(unsigned char uwChan,unsigned char ucEnable);
void fpga_bsp_init(void);


#endif
