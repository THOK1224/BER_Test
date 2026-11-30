# LOG：施工记录

> 只记录实际实施的操作，按轮次倒序排列（编号越大越新，L1 为最初一轮）。决策原因和影响面写在对应条目下。

## L9 2026-11-30 I²C 驱动与 Si5351A 时钟配置

驱动部分：
- 新增 `drv_iic.c/h`：PIO 位翻转 I²C 主机（SCL=`iic_clk`/P1，SDA=`iic_sda`/P2），标准模式 100kHz，提供初始化、寄存器读写、多字节 burst、repeated start 读；每字节检查 ACK，无应答返回错误；SDA 方向用 `ALTERA_AVALON_PIO_DIRECTION_INPUT/OUTPUT`。
- 新增 `si5351.c/h`（初版文件名 `drv_si5351`，按要求改为 `si5351`）：固定 VCO 800MHz（25MHz×32），每路 MultiSynth 分数分频 + R 分频，生成 4 路 N×64k。
- 初始化寄存器：reg3=0xF0、reg9=0xFF（屏蔽 OEB 引脚，OE 未接入）、reg15=0x00、reg16~19=0x0F、reg20~23=0x80/0x80/0xC0/0x80（含 FBA_INT）、reg24=0x00、PLLA=32、reg149=0x00（关展频）、reg165~168=0、reg177=0xAC、reg183=0xD2（10pF）。
- 分频计算用整数运算：R 从 1 翻倍到分频比 ≤2048，a/b/c 约分后按 AN619 公式算 P1/P2/P3；分频比是偶数整数时开 MSx_INT。
- `iic_set_oe` 为占位空实现，OE（FPGA 引脚 R1）暂由 FPGA 侧控制，软件不调用。

业务改动（本轮单独说明）：
- ~~`xdsl_init()` 开头调用 `si5351_init()`~~，再按默认 1024k 设置四路输出（这一部分调用已被用户改掉）。
- `xdsl_set_param()` 在模块参数下发后调用 `si5351_set_freq()`，线路时钟跟随通道速率。
- 自适应模式（RATE_AUTO）暂定关闭该路时钟输出，等业务确认后再定。

验证：编译零告警；链接通过；12 个速率档的分频寄存器反算频率与目标一致（误差 <1e-6 kHz）；Si5351 输出尚未上板用示波器验证。

## L8 2026-11-30 接口声明规范化与通道/误码解耦

分两步实施：

1) 接口声明规范化：
- 删掉源文件里的本地 `extern` 声明（BER_Test.c 的 `serial_menu_init`、drv_uart.c 的 `serial_cli_init`），改成包含对应头文件。
- 头文件补声明：cmdline.h 加 `serial_cli_init`，drv_fpga.h 加 `fpga_get_chan_second_cnts`（原来错放在 BER_Test.h），BER_Test.h 加 `xdsl_status_update`。
- serial_slip_cfg.c 补 `#include "BER_Test.h"` 消除隐式声明；`UINT_MAX32` 移进 `#if 0` 的旧实现里，不再是对外全局。

2) 通道/误码解耦：
- 通道数据 `tline`、速率换算、FPGA 配置字组装、`xdsl_set_param`、`xdsl_status_update`、计数清零（改名 `xdsl_reset_counts`）、`bert_get_line_fd`、默认参数初始化（`xdsl_init`）全部搬进 xdsl_string 模块。
- BER_Test 只剩误码采样、BER 计算和主循环，`bert_line_init()` 只调 `xdsl_init()`。
- 通道数据结构/枚举/参数表/接口声明从 BER_Test.h 移到 xdsl_string.h；菜单接口声明移入 serial_menu.h；BER_Test.h 只给顶层自用。
- 菜单和协议层改为包含 xdsl_string.h，`bert_rest_biterr_cnt` 的调用点改成 `xdsl_reset_counts`。
- `bert_get_line_fd` 返回类型由 `const line_t *` 改成 `line_t *`（BER_Test 要写误码结果，菜单仍按 const 用）。

验证：搬迁代码逐行比对无丢失；类型定义与旧头文件一致；编译只剩串口协议原有的 2 条变量未使用告警；`.text/.rodata/.bss` 与解耦前一致。

## L7 2026-11-30 制式/模式参数表驱动

- xdsl_string 新增 `menu_ftm_t`、`menu_mode_t` 两张表：制式/模式的显示名、速率上限、是否允许自适应、切换制式时的速率修正都收进表里。
- serial_menu 的切制式、切模式、设速率逻辑改成查表；回绕点取表长度，表长和枚举用 `_Static_assert` 对齐（`MENU_FTM_NUM == SHDSL_FTM_INVALID`、`MENU_MODE_NUM == AUTO_MODE + 1`）。
- 删除 `pstr_LineFTM`、`pstr_LineMODE`，菜单显示和 BER_Test 日志统一查表。
- 新旧规则用 5 种制式 × 13 种速率全组合比对，接受/速率修正结果一致；编译零告警。

## L6 2026-11-27 PC 菜单可读性重构与参数下发修复

- serial_menu 按键处理拆开：新增 `_menu_key_to_action()` 把收到的字节转成动作枚举，`SerialMenu_Proc()` 只做分发；每个动作对应一个 `_menu_*()` 功能函数，单独成区。
- 文件补文件头，按“结构定义区 + 5 层”分区：内部工具函数区、界面绘制区、按键解析区、按键功能函数区、按键分发与对外接口区。
- 只被 NX64 菜单用到的 `my_atoi`、`ucchar_buff`、`ucnum` 用 `#ifdef CFG_MENU_NX64` 包住；暂时没有调用点的 `debug_print`、`menu_loopback_show` 用 `MENU_DEBUG_TOOL` 包住。菜单常开后编译零告警。
- 数字键的速率判断改成 if/else if/else 配对，行为不变（战网仍不限速率，留了注释）；切到自适应模式时加一行提示（FPGA 侧未实现）；回车键原来是靠落到刷新分支重绘菜单，现在显式调用刷新。
- `xdsl_set_param()` 改成“参数全相同就直接返回”，日志格式里多余的 `%s` 删掉；菜单改参数不会再每次按键都重发配置帧。

## L5 2026-11-27 串口链路修复、通道映射与 BSP 注释

- `serial_slip_cfg.c`：`ucdev>=2` 改成 `ucdev >= UARTDEV_MAX`。旧判断是老板卡枚举留下的魔数，新枚举下通道 1~3 会被误拦。
- 通道映射改成新板 1:1：`logic_chan2dev` 返回 `UARTDEV_CFG0 + dwchan`，逻辑通道和模块物理通道互转也按 1:1 处理；SLIP 改成在 CFG0~CFG3 四路串口上注册。
- `cmdline.c`：上下键重绘时把输入缓冲直接当格式串，改成 `LOG_PRINTF("%s", ...)`，避免输入里的 `%` 读栈导致乱码或跑飞。
- `logger.c`：增加 level/type 越界判断，超出范围直接丢弃，避免 `log_level_str[]`/`log_type_str[]` 下标越界。
- `system.h`：按小节补中文说明（内核、Avalon 总线、各串口、定时器、I2C PIO 等）。该文件由 BSP 生成，重新生成后这些注释会丢失。

## L4 2026-11-27 通道配置字位宽修复

- `fpga_set_chan_cfg()` 形参由 `unsigned short` 改成 `unsigned int`（drv_fpga.c、drv_fpga.h），修复通道配置字高 16 位（主从/制式/速率档位）被截断的问题。之前只有 N×64 写进了 FPGA，通道配置实际未生效。
- `fpga_get_chan_cfg()` 去掉 `& 0xff`，改为返回完整 32 位配置字。
- 在误码读取、通道配置读写三处补充注释，写明改动点和原因。

## L3 2026-11-27 寄存器核对与修复

- SPEC 补充串口/时钟/模块接口等网络映射表，以及 FPGA 读写寄存器表。
- 修复误码计数低 32 位读错寄存器：原来读的是总比特数低 32 位（0x04），导致误码率恒在 100% 附近，改为读误码数低 32 位（0x02）。
- 新增 BERT 使能寄存器 0x0a 的接口 `fpga_set_chan_bert_en()`，在 `bert_update()` 判定同步状态变化时开关计数。该寄存器是 4 通道位图、读地址又被通道 2 的读寄存器占用（读不回来），所以函数里用一个 static 影子掩码维护 4 位，避免写一个通道把其它通道清掉。
- 规范对齐：`tline`、`rate_to_index`、`index_to_rate`、`bert_update`、`bert_task_poll`、`bert_line_init`、`pmenu_name`、`cmdlist` 共 8 处加 static；`serial_slip_cfg.h` 补 `serial_slip_cfg_init()` 声明；`AUTO_MODE` 加说明（FPGA 侧自适应未实现，接口先保留）。
- 未处理：版本寄存器 0x24（寄存器文档未定义）、rate_idx 表与 FPGA 对齐、64 位计数器分两次读的撕裂风险、LINE/蜂鸣器/TDM over ETH 寄存器。

## L2 2026-11-27 定时器解耦

- 新增 `drv_timer.c/h`，从 `drv_fpga` 迁出 1ms 定时器中断、`timer0_init()`、`get_timestamp()`、`sys_time_passed()` 和时间戳变量；时间戳改为 static，`timer0_init()` 从 static 改为对外接口（`fpga_bsp_init()` 要调用）。
- `drv_fpga.c/h` 只保留寄存器读写；`BER_Test.h`、`slip.c`、`serial_slip_cfg.c` 增加 `drv_timer.h` 引用；Makefile 增加 `source/drv_timer.c`。
- 影响面：程序大小基本不变（约 30KB），调用方接口名未变。

## L1 2026-11-27 源码注释规范化

- 全部源码补文件头、分区注释、重要函数说明；删除成片的空注释，英文注释改中文。`re_snprintf`、`serial_menu` 未处理。
- 分层统一为 2~3 层，去掉变量区、结构定义区这类临时分区。
- 只改注释：用注释剥离器比对，代码零改动；文件编码保持（UTF-8 带 BOM，`xdsl_string.c` 为 GBK）。
