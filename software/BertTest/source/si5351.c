/**
 *******************************************************************************
 * @file  si5351.c
 * @brief Si5351A 时钟发生器驱动：4 路 N×64k 输出（CLK0~CLK3）
 * 说明: 基准 25MHz 晶振，固定 VCO 800MHz（PLL A 倍频 32），
 *       每路用 MultiSynth 分数分频 + R 分频得到 N×64k 时钟；
 *       OE（OEB，FPGA 引脚 R1）暂未接入软件，初始化时用 reg9 屏蔽该引脚
 *******************************************************************************
 */
#include "drv_iic.h"
#include "drv_timer.h"
#include "si5351.h"

/* Si5351 寄存器地址（AN619） */
#define SI5351_REG_CLK_OEB     0x03   /* CLKx 输出使能，1=关闭 */
#define SI5351_REG_OEB_MASK    0x09   /* OEB 引脚控制屏蔽，1=不受引脚控制 */
#define SI5351_REG_PLL_SRC     0x0F   /* PLL 输入源，0=晶振 */
#define SI5351_REG_CLK0_CTL    0x10   /* CLK0~CLK3 控制，每路一个字节 */
#define SI5351_REG_CLK4_CTL    0x14   /* CLK4~CLK7 控制 */
#define SI5351_REG_DIS_STATE   0x18   /* CLK0~3 关闭时的电平 */
#define SI5351_REG_PLLA        0x1A   /* PLLA 反馈分频，8 字节 */
#define SI5351_REG_MS0         0x2A   /* MS0 分频，8 字节，MS1~MS3 依次 +8 */
#define SI5351_REG_SS_EN       0x95   /* 展频使能，bit7=1 开 */
#define SI5351_REG_PHASE0      0xA5   /* CLK0~CLK3 相位偏移，每路一个字节 */
#define SI5351_REG_PLL_RST     0xB1   /* PLL 软复位，写 0xAC */
#define SI5351_REG_XTAL_CL     0xB7   /* 晶振内部负载电容，0xD2=10pF */

/* CLKx 控制字：PDN=0、源=PLLA、不反相、源选 MultiSynth、驱动 8mA */
#define SI5351_CLK_CTL_FRAC    0x0F   /* 分数模式 */
#define SI5351_CLK_CTL_INT     0x4F   /* 整数模式（分频比为偶数整数时用） */

#define SI5351_I2C_ADDR        0x60   /* A0 接地 */
#define SI5351_VCO_KHZ         800000u/* 25MHz × 32 */
#define SI5351_PLL_MULT        32
#define SI5351_DEF_RATE_KHZ    1024   /* 与 xdsl 默认速率一致 */

static unsigned int s_curr_khz[SI5351_CH_NUM];
static unsigned char s_uc_dis_mask;

/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：寄存器读写、分频计算、MultiSynth 写入
 *
 * ==========================================================================*/
static void _si5351_delay_ms(unsigned int dwMs)
{
	unsigned int dwStart = get_timestamp();

	while(sys_time_passed(dwStart) < dwMs)
	{
	}
}

static unsigned char _si5351_write_reg(unsigned char ucReg,unsigned char ucVal)
{
	return iic_write_reg(SI5351_I2C_ADDR,ucReg,&ucVal,1);
}

static unsigned char _si5351_write_burst(unsigned char ucReg,const unsigned char *pucBuf,unsigned int dwLen)
{
	return iic_write_reg(SI5351_I2C_ADDR,ucReg,pucBuf,dwLen);
}

static unsigned int _si5351_gcd(unsigned int dwA,unsigned int dwB)
{
	unsigned int dwTmp;

	while(0 != dwB)
	{
		dwTmp = dwA % dwB;
		dwA = dwB;
		dwB = dwTmp;
	}
	return dwA;
}

/* R 分频寄存器编码：0=÷1，1=÷2，...，7=÷128 */
static unsigned char _si5351_log2_r(unsigned int dwR)
{
	unsigned char ucN = 0;

	while(dwR > 1)
	{
		dwR >>= 1;
		ucN++;
	}
	return ucN;
}

/* 写 PLLA 反馈分频（a + b/c） */
static unsigned char _si5351_write_pll(unsigned int dwA,unsigned int dwB,unsigned int dwC)
{
	unsigned int dwP1,dwP2;
	unsigned char ucBuf[8];

	dwP1 = 128 * dwA + (128 * dwB) / dwC - 512;
	dwP2 = 128 * dwB - dwC * ((128 * dwB) / dwC);

	ucBuf[0] = (unsigned char)((dwC >> 8) & 0xFF);
	ucBuf[1] = (unsigned char)(dwC & 0xFF);
	ucBuf[2] = (unsigned char)((dwP1 >> 16) & 0x03);
	ucBuf[3] = (unsigned char)((dwP1 >> 8) & 0xFF);
	ucBuf[4] = (unsigned char)(dwP1 & 0xFF);
	ucBuf[5] = (unsigned char)((((dwC >> 16) & 0x0F) << 4) | ((dwP2 >> 16) & 0x0F));
	ucBuf[6] = (unsigned char)((dwP2 >> 8) & 0xFF);
	ucBuf[7] = (unsigned char)(dwP2 & 0xFF);

	return _si5351_write_burst(SI5351_REG_PLLA,ucBuf,8);
}

/* 写某路 MultiSynth 分频（a + b/c）和 R 分频 */
static unsigned char _si5351_write_ms(unsigned char ucCh,unsigned int dwA,unsigned int dwB,unsigned int dwC,unsigned char ucRlog)
{
	unsigned int dwP1,dwP2;
	unsigned char ucBuf[8];

	dwP1 = 128 * dwA + (128 * dwB) / dwC - 512;
	dwP2 = 128 * dwB - dwC * ((128 * dwB) / dwC);

	ucBuf[0] = (unsigned char)((dwC >> 8) & 0xFF);
	ucBuf[1] = (unsigned char)(dwC & 0xFF);
	ucBuf[2] = (unsigned char)((ucRlog << 4) | ((dwP1 >> 16) & 0x03));
	ucBuf[3] = (unsigned char)((dwP1 >> 8) & 0xFF);
	ucBuf[4] = (unsigned char)(dwP1 & 0xFF);
	ucBuf[5] = (unsigned char)((((dwC >> 16) & 0x0F) << 4) | ((dwP2 >> 16) & 0x0F));
	ucBuf[6] = (unsigned char)((dwP2 >> 8) & 0xFF);
	ucBuf[7] = (unsigned char)(dwP2 & 0xFF);

	return _si5351_write_burst((unsigned char)(SI5351_REG_MS0 + 8 * ucCh),ucBuf,8);
}

/* 按频率算 R、a、b、c 并写寄存器；dwKhz 已确保非 0 */
static unsigned char _si5351_set_ch(unsigned char ucCh,unsigned int dwKhz)
{
	unsigned int dwR,dwDen,dwA,dwRem,dwB,dwC,dwGcd;
	unsigned char ucRet;

	dwR = 1;
	while(SI5351_VCO_KHZ > (2048u * (dwKhz * dwR)))
	{
		dwR <<= 1;
	}

	dwDen = dwKhz * dwR;
	dwA = SI5351_VCO_KHZ / dwDen;
	dwRem = SI5351_VCO_KHZ % dwDen;
	if(0 == dwRem)
	{
		dwB = 0;
		dwC = 1;
	}
	else
	{
		dwGcd = _si5351_gcd(dwRem,dwDen);
		dwB = dwRem / dwGcd;
		dwC = dwDen / dwGcd;
	}

	ucRet = _si5351_write_ms(ucCh,dwA,dwB,dwC,_si5351_log2_r(dwR));
	if(SI5351_OK != ucRet)
	{
		return SI5351_ERR_IIC;
	}

	/* 分频比是偶数整数时开整数模式，降低抖动 */
	if((0 == dwB) && (0 == (dwA & 0x01)))
	{
		ucRet = _si5351_write_reg((unsigned char)(SI5351_REG_CLK0_CTL + ucCh),SI5351_CLK_CTL_INT);
	}
	else
	{
		ucRet = _si5351_write_reg((unsigned char)(SI5351_REG_CLK0_CTL + ucCh),SI5351_CLK_CTL_FRAC);
	}
	if(SI5351_OK != ucRet)
	{
		return SI5351_ERR_IIC;
	}

	s_curr_khz[ucCh] = dwKhz;
	return SI5351_OK;
}

/* ============================================================================
 *
 * 【第 2 层】对外接口区：初始化、频率设置、输出使能、寄存器回读
 *
 * ==========================================================================*/
/**
 * @brief 初始化 Si5351A：关输出、配 800MHz VCO、四路默认 2048k、开输出
 * @note 本料号（B04552）的 OTP 上电配置未知，复位后可能已经有输出频率：
 *       1. 稳妥做法是用 OE 先把输出关掉再配置，但 OE（FPGA 引脚 R1）
 *          目前还没接入软件，所以这里只能在配置过程中接受短暂输出；
 *       2. 也可以先用 si5351_read_reg 把 reg0/3/9/15/16~19/22/26~33/
 *          149/183 读出来，确认 OTP 的实际配置；
 *       3. 驱动里把 reg9 写成 0xFF，让 OEB 引脚不参与输出控制，
 *          这样即使 OE 悬空或被拉高，配置完成后也能正常出时钟；
 *          等 OE 接好后把这一字节改回 0x00，恢复引脚控制。
 * @note 内部会忙等约 10ms 等 PLL 锁定，需要在 fpga_bsp_init() 之后调用。
 */
void si5351_init(void)
{
	unsigned char i;

	_si5351_write_reg(SI5351_REG_CLK_OEB,0xFF);/* 先关全部输出 */
	_si5351_write_reg(SI5351_REG_OEB_MASK,0xFF);/* OEB 引脚暂时不控制输出 */

	for(i = 0;i < SI5351_CH_NUM;i++)
	{
		_si5351_write_reg((unsigned char)(SI5351_REG_CLK0_CTL + i),SI5351_CLK_CTL_FRAC);
	}

	/* CLK4~CLK7 关掉，CLK6 控制字里的 bit6 是 FBA_INT（PLL 整数模式） */
	_si5351_write_reg(SI5351_REG_CLK4_CTL,0x80);
	_si5351_write_reg((unsigned char)(SI5351_REG_CLK4_CTL + 1),0x80);
	_si5351_write_reg((unsigned char)(SI5351_REG_CLK4_CTL + 2),0xC0); // PLL 分频 32 是偶数整数，开整数模式降抖动
	_si5351_write_reg((unsigned char)(SI5351_REG_CLK4_CTL + 3),0x80);

	_si5351_write_reg(SI5351_REG_DIS_STATE,0x00);/* 关闭时输出低电平 */
	_si5351_write_reg(SI5351_REG_PLL_SRC,0x00);/* PLL 源 = 晶振 */

	_si5351_write_pll(SI5351_PLL_MULT,0,1);

	for(i = 0;i < SI5351_CH_NUM;i++)
	{
		_si5351_set_ch(i,SI5351_DEF_RATE_KHZ);
		_si5351_write_reg((unsigned char)(SI5351_REG_PHASE0 + i),0x00);
	}

	_si5351_write_reg(SI5351_REG_SS_EN,0x00);/* 关展频 */
	_si5351_write_reg(SI5351_REG_XTAL_CL,0xD2);/* 10pF 内部负载电容 */
	_si5351_write_reg(SI5351_REG_PLL_RST,0xAC);/* 复位 PLL A/B */

	_si5351_delay_ms(10);

	s_uc_dis_mask = 0;
	_si5351_write_reg(SI5351_REG_CLK_OEB,0xF0);/* 开 CLK0~3，关 CLK4~7 */
}

/**
 * @brief 设置某路输出频率
 * @param ucCh 通道号 0~3，对应芯片 CLK0~CLK3
 * @param dwKhz 输出频率（kHz），传 SI5351_FREQ_AUTO 表示自适应速率
 * @return SI5351_OK 成功；SI5351_ERR_IIC 写入失败；SI5351_ERR_PARAM 参数错误；
 *         SI5351_ERR_AUTO 自适应模式，该路时钟已关闭
 * @note AUTO 目前暂定关闭该路输出，等业务确认后再改；
 *       正常频率下发后该路输出会自动打开。
 */
unsigned char si5351_set_freq(unsigned char ucCh,unsigned int dwKhz)
{
	unsigned char ucRet;

	if(ucCh >= SI5351_CH_NUM)
	{
		return SI5351_ERR_PARAM;
	}

	if(SI5351_FREQ_AUTO == dwKhz)
	{
		s_uc_dis_mask |= (unsigned char)(1 << ucCh);
		_si5351_write_reg(SI5351_REG_CLK_OEB,(unsigned char)(0xF0 | s_uc_dis_mask));
		s_curr_khz[ucCh] = SI5351_FREQ_AUTO;
		return SI5351_ERR_AUTO;
	}

	if(0 == dwKhz)
	{
		return SI5351_ERR_PARAM;
	}

	if(s_curr_khz[ucCh] == dwKhz)
	{
		return SI5351_OK;
	}

	ucRet = _si5351_set_ch(ucCh,dwKhz);
	if(SI5351_OK != ucRet)
	{
		return ucRet;
	}

	/* 该路之前可能被 AUTO 关掉，这里重新打开 */
	s_uc_dis_mask &= (unsigned char)(~(1 << ucCh));
	_si5351_write_reg(SI5351_REG_CLK_OEB,(unsigned char)(0xF0 | s_uc_dis_mask));

	return SI5351_OK;
}

/**
 * @brief 按 N×64k 设置某路输出
 * @param ucCh 通道号 0~3
 * @param dwN 倍频数 N（1~394，对应 64k~25216k；传 0 按自适应处理）
 */
void si5351_set_rate_n(unsigned char ucCh,unsigned int dwN)
{
	if(0 == dwN)
	{
		si5351_set_freq(ucCh,SI5351_FREQ_AUTO);
		return;
	}

	si5351_set_freq(ucCh,dwN * 64);
}

/**
 * @brief 设置四路输出开关
 * @param ucMask 位掩码，bit0~bit3 对应 CLK0~CLK3，1 使能 0 关闭
 */
void si5351_output_enable(unsigned char ucMask)
{
	s_uc_dis_mask = (unsigned char)((~ucMask) & 0x0F);
	_si5351_write_reg(SI5351_REG_CLK_OEB,(unsigned char)(0xF0 | s_uc_dis_mask));
}

/**
 * @brief 复位 PLLA/PLLB
 * @note 写 reg177=0xAC，芯片自清零；复位后需要等 PLL 重新锁定
 */
void si5351_reset(void)
{
	_si5351_write_reg(SI5351_REG_PLL_RST,0xAC);
}

/**
 * @brief 读一个寄存器，用于确认 OTP 配置或调试
 * @param ucReg 寄存器地址
 * @param pucVal 读出的值
 * @return 0 成功，非 0 为 I2C 错误码（见 drv_iic.h）
 */
unsigned char si5351_read_reg(unsigned char ucReg,unsigned char *pucVal)
{
	return iic_read_reg(SI5351_I2C_ADDR,ucReg,pucVal,1);
}
