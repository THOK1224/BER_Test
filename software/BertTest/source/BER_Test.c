/**
 *******************************************************************************
 * @file  BER_Test.c
 * @brief 顶层误码测试：FPGA 计数采样、BER 计算、主循环
 * 说明: 通道数据和参数下发在 xdsl 模块，这里只负责误码统计和程序入口
 *******************************************************************************
 */
#include "BER_Test.h"
#include "serial_menu.h"

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：统计时长换算
 *
 * ==========================================================================*/
/**
 * @brief 用 FPGA 秒计数换算统计时长
 * @param ptmer 统计时长
 * @param dwseconds_cnts 同步期内的秒计数
 */
static void bert_timer_update(struct timer_t *ptmer,unsigned int dwseconds_cnts)
{
	#if 0
	unsigned short second;
	unsigned short minute;

	second = ptmer->seconds + 1;
	ptmer->seconds = second %60;
	
	minute = ptmer->ucminute + (second /60);
	ptmer->ucminute = minute %60;
	ptmer->ucHour = ptmer->ucHour + minute/60;
	#endif
	ptmer->seconds  = dwseconds_cnts % 60;
	ptmer->ucminute  = (dwseconds_cnts / 60) % 60;
	ptmer->ucHour = (dwseconds_cnts / 3600) % 24;
	ptmer->uwday  = dwseconds_cnts / 86400;
	
}

/* ============================================================================
 *
 * 【第 2 层】误码采样区：读 FPGA 计数、计算 BER、轮询通道
 *
 * ==========================================================================*/
/**
 * @brief 读 FPGA 计数器更新通道数据；秒计数变化时重算误码率
 * @param ptline 通道数据
 */
static void bert_update(line_t *ptline)
{
	unsigned int dwvalue;
	unsigned long long bit_cnts;
	unsigned int dwbert_sync =0;


	dwvalue = fpga_get_chan_sync_status(ptline->uwchan);

	// 最高位为同步锁定标志
	if(0x80000000 & dwvalue)
	{
		dwbert_sync =1;
		// 低 16 位为失步次数
		ptline->dwbert_sync_cnts = dwvalue & 0xffff;
		// 误码总比特数：高 32 位 + 低 32 位拼成 64 位
		// 低 32 位原来误读成总比特数低 32 位（0x04），会让误码率恒在 100% 附近
		bit_cnts = fpga_get_chan_biterr_H(ptline->uwchan);
		bit_cnts<<=32;
		dwvalue = fpga_get_chan_biterr_L(ptline->uwchan);
		ptline->dwbiterrsum = (bit_cnts | dwvalue);

		// 传输总比特数：高 32 位 + 低 32 位拼成 64 位
		bit_cnts = fpga_get_chan_bitcnts_H(ptline->uwchan);
		bit_cnts<<=32;
		dwvalue = fpga_get_chan_bitcnts_L(ptline->uwchan);		
		ptline->dwbitsum= (bit_cnts | dwvalue);

		// 误码率改在秒计数变化时计算，这段先留作对照
		#if 0
		 if(ptline->dwbitsum != 0ULL)
	 	 {
			ptline->ibiterr =(long double)ptline->dwbiterrsum / (long double)ptline->dwbitsum;
	 	 }
		#endif
		
	}
	// 同步状态变化时同步到通道数据
	if(dwbert_sync!=ptline->dwbert_sync_status)
  	{
		ptline->dwbert_sync_status =dwbert_sync;
		fpga_set_chan_bert_en(ptline->uwchan, dwbert_sync);
  	}
	
	// 秒计数变化时才更新时间与误码率
	dwvalue = fpga_get_chan_second_cnts(ptline->uwchan);
	if(dwvalue!=ptline->dwbert_second_cnts)
	{
		bert_timer_update(&ptline->runtimer,dwvalue);
		ptline->dwbert_second_cnts = dwvalue ;

		if(ptline->dwbitsum != 0ULL)
	 	 {
			ptline->ibiterr =(long double)ptline->dwbiterrsum / (long double)ptline->dwbitsum;
	 	 }
	}
		
	menu_line_update(ptline->uwchan);
}

/**
 * @brief 主循环轮询：每 500ms 刷一路
 */
static void bert_task_poll(void)
{
	line_t *ptline;
	
	static unsigned short uwchan =0;

	uwchan++;
	if(uwchan >=LINE_NUM )
		uwchan =0;
	
	ptline = bert_get_line_fd(uwchan);

	
	if( sys_time_passed(ptline->dwtimetick) >= 500)
	{	
		ptline->dwtimetick = get_timestamp();
		
		bert_update(ptline);
	}

}

/* ============================================================================
 *
 * 【第 3 层】初始化与主循环区
 *
 * ==========================================================================*/
/**
 * @brief 顶层初始化：通道默认参数交给 xdsl 模块
 */
static void bert_line_init(void)
{
	iic_init();		// I2C 总线初始化：PIO 方向、两根线拉高、必要时清总线
	si5351_init();	// 时钟芯片先初始化，4 路输出默认 1024k
	xdsl_init();	// 通道默认参数 + 下发
}

int main(void)
{	
	fpga_bsp_init();	// 1ms 定时器 + 7 路串口	
	bert_line_init();	// 通道参数 + 时钟
	serial_menu_init();	// 菜单打印

	while(1)
	{
		drv_uart_task();
		bert_task_poll();
	}
}
