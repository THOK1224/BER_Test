/**
 *******************************************************************************
 * @file  drv_iic.c
 * @brief I2C 主机驱动（PIO 位翻转）：SCL=P1，SDA=P2
 * 说明: 按标准模式 100kHz 实现，每字节检查 ACK，无应答直接返回错误；
 *       总线上挂 Si5351A（A0 接地，地址 0x60）和 SHT3x，驱动按通用主机做
 *******************************************************************************
 */
#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "drv_iic.h"

/* 半周期延时循环次数：按 100kHz 估算，实测时用示波器调整 */
#define IIC_DELAY_LOOP 50

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：延时、SDA 方向、时序原语、字节收发
 *
 * ==========================================================================*/
static void _iic_delay(void)
{
	volatile unsigned int i;

	for(i = 0;i < IIC_DELAY_LOOP;i++)
	{
	}
}

static void _iic_scl_out(unsigned char ucLevel)
{
	IOWR_ALTERA_AVALON_PIO_DATA(IIC_CLK_BASE,ucLevel ? 1 : 0);
}

static void _iic_sda_dir(unsigned char ucOut)
{
	IOWR_ALTERA_AVALON_PIO_DIRECTION(IIC_SDA_BASE,
		ucOut ? ALTERA_AVALON_PIO_DIRECTION_OUTPUT : ALTERA_AVALON_PIO_DIRECTION_INPUT);
}

static void _iic_sda_out(unsigned char ucLevel)
{
	_iic_sda_dir(1);
	IOWR_ALTERA_AVALON_PIO_DATA(IIC_SDA_BASE,ucLevel ? 1 : 0);
}

static unsigned char _iic_sda_in(void)
{
	_iic_sda_dir(0);
	return (unsigned char)(IORD_ALTERA_AVALON_PIO_DATA(IIC_SDA_BASE) & 0x01);
}

/* 起始条件：SCL 高时 SDA 由高变低 */
static void _iic_start(void)
{
	_iic_sda_out(1);
	_iic_scl_out(1);
	_iic_delay();
	_iic_sda_out(0);
	_iic_delay();
	_iic_scl_out(0);
	_iic_delay();
}

/* 停止条件：SCL 高时 SDA 由低变高 */
static void _iic_stop(void)
{
	_iic_scl_out(0);
	_iic_sda_out(0);
	_iic_delay();
	_iic_scl_out(1);
	_iic_delay();
	_iic_sda_out(1);
	_iic_delay();
	_iic_sda_dir(0);// 释放 SDA，总线回到空闲
}

/* 写一个字节，返回 0 表示收到应答 */
static unsigned char _iic_write_byte(unsigned char ucData)
{
	unsigned char i;
	unsigned char ucAck;

	for(i = 0;i < 8;i++)
	{
		_iic_sda_out((ucData & 0x80) ? 1 : 0);
		ucData <<= 1;
		_iic_delay();
		_iic_scl_out(1);
		_iic_delay();
		_iic_scl_out(0);
		_iic_delay();
	}

	_iic_sda_dir(0);// 释放 SDA，准备读应答
	_iic_delay();
	_iic_scl_out(1);
	_iic_delay();
	ucAck = _iic_sda_in();// 第 9 个时钟高电平期间采样

	_iic_scl_out(0);
	_iic_delay();

	return ucAck;
}

/* 读一个字节，ucAck=1 表示回应答，0 表示回非应答 */
static unsigned char _iic_read_byte(unsigned char ucAck)
{
	unsigned char i;
	unsigned char ucData = 0;

	_iic_sda_dir(0);
	for(i = 0;i < 8;i++)
	{
		ucData <<= 1;
		_iic_delay();
		_iic_scl_out(1);
		_iic_delay();
		ucData |= _iic_sda_in();
		_iic_scl_out(0);
		_iic_delay();
	}

	_iic_sda_out(ucAck ? 0 : 1);// 第 9 个时钟回应答
	_iic_delay();
	_iic_scl_out(1);
	_iic_delay();
	_iic_scl_out(0);
	_iic_sda_dir(0);
	_iic_delay();

	return ucData;
}

/* ============================================================================
 *
 * 【第 2 层】对外接口区：初始化、寄存器读写、OE 控制
 *
 * ==========================================================================*/
/**
 * @brief I2C 主机初始化：释放总线并恢复到空闲态
 */
void iic_init(void)
{
	_iic_sda_dir(0);
	_iic_scl_out(0);
	_iic_delay();
	_iic_sda_out(0);
	_iic_delay();
	_iic_scl_out(1);
	_iic_delay();
	_iic_sda_out(1);// 补一个 STOP，让从机复位到空闲
	_iic_delay();
	_iic_sda_dir(0);
}

/**
 * @brief 写设备寄存器，支持连续写多个字节（地址自增）
 * @param ucDev 7 位设备地址（不含读写位）
 * @param ucReg 寄存器地址
 * @param pucData 待写数据
 * @param dwLen 数据长度
 * @return IIC_OK 成功；IIC_ERR_NACK 无应答；IIC_ERR_PARAM 参数错误
 */
unsigned char iic_write_reg(unsigned char ucDev,unsigned char ucReg,const unsigned char *pucData,unsigned int dwLen)
{
	unsigned int i;

	if((0 == dwLen) || (0 == pucData))
	{
		return IIC_ERR_PARAM;
	}

	_iic_start();

	if(0 != _iic_write_byte((unsigned char)((ucDev << 1) | 0x00)))
	{
		_iic_stop();
		return IIC_ERR_NACK;
	}
	if(0 != _iic_write_byte(ucReg))
	{
		_iic_stop();
		return IIC_ERR_NACK;
	}

	for(i = 0;i < dwLen;i++)
	{
		if(0 != _iic_write_byte(pucData[i]))
		{
			_iic_stop();
			return IIC_ERR_NACK;
		}
	}

	_iic_stop();
	return IIC_OK;
}

/**
 * @brief 读设备寄存器，支持连续读多个字节（地址自增）
 * @param ucDev 7 位设备地址（不含读写位）
 * @param ucReg 寄存器地址
 * @param pucData 读出的数据
 * @param dwLen 数据长度
 * @return IIC_OK 成功；IIC_ERR_NACK 无应答；IIC_ERR_PARAM 参数错误
 * @note 用 repeated start 切换成读方向，符合 Si5351A 的读时序
 */
unsigned char iic_read_reg(unsigned char ucDev,unsigned char ucReg,unsigned char *pucData,unsigned int dwLen)
{
	unsigned int i;

	if((0 == dwLen) || (0 == pucData))
	{
		return IIC_ERR_PARAM;
	}

	_iic_start();

	if(0 != _iic_write_byte((unsigned char)((ucDev << 1) | 0x00)))
	{
		_iic_stop();
		return IIC_ERR_NACK;
	}
	if(0 != _iic_write_byte(ucReg))
	{
		_iic_stop();
		return IIC_ERR_NACK;
	}

	_iic_start();// repeated start

	if(0 != _iic_write_byte((unsigned char)((ucDev << 1) | 0x01)))
	{
		_iic_stop();
		return IIC_ERR_NACK;
	}

	for(i = 0;i < dwLen;i++)
	{
		pucData[i] = _iic_read_byte((i < (dwLen - 1)) ? 1 : 0);
	}

	_iic_stop();
	return IIC_OK;
}

/**
 * @brief 控制 Si5351A 输出使能（占位接口，暂未接入软件）
 * @param ucEnable 1 使能输出，0 关闭输出
 * @note OE 接 FPGA 引脚 R1，当前 Qsys 里没有对应的 PIO 或本地总线寄存器，
 *       软件还控制不到，所以这里先留空实现；等确认 FPGA 侧的驱动方式后，
 *       再补成写 PIO 或写 fpga_local_bus 寄存器的实现。
 * @note 预期调用点：
 *       1. Si5351A 初始化、频率配置完成后使能输出；
 *       2. 重新配置 PLL/分频器前先关闭输出，避免出现毛刺时钟；
 *       3. 上电自检或线路关闭时关闭输出。
 */
void iic_set_oe(unsigned char ucEnable)
{
	(void)ucEnable;
}
