# BERT_tester：四路低速传输模块误码测试工装（Nios II 软件）

## 一、项目概况

给 4 路低速远传模块（G.SHDSL 类）做端到端误码测试的工装板。FPGA 内做 PRBS15 收发与误码统计，Nios II 软核负责配置模块参数、产生线路时钟、汇总误码率并通过 PC 串口交互。

- 当前阶段：硬件侧已完成，软件正从老板卡（EP4CE22，144 脚）向新板（10CL025YU256）迁移。通信、计时、寄存器访问、误码统计、I²C 与 Si5351A 时钟配置已接入，Si5351 输出尚未上板验证。
- 维护范围：只维护 `software/BertTest/source`，BSP 由工具生成、不手改。
- 入口：`software/BertTest/source/BER_Test.c` 中的 `main()`。

## 二、硬件架构

| 部分 | 内容 | 软件关注点 |
|---|---|---|
| 主控 | FPGA 10CL025YU256（Cyclone 10 LP，256 脚）。原理图器件框沿用 `EP3C25F256` 符号，按 10CL025 对待 | 引脚、寄存器由 FPGA 侧定义，软件只按地址访问 |
| 配置存储 | GD25Q64 QSPI Flash（8MB） | bitstream 与 Nios 程序都烧在这，上电自动加载 |
| 系统时钟 | 16.384MHz 晶振 → PLL 输出 65.536MHz | CPU、Avalon 总线、定时器基准 |
| 线路时钟 | Si5351A，I²C 配置，4 路输出接 1~4 路的 `TXC` | **N×64k 发送时钟由软件计算并写入 Si5351A** |
| 模块接口 | CON1/CON2 各 2 路，共 4 路。每路含 9600 管理串口、MODE0/1、MS、RATE0~3、PWR-ON、BOARD-ID、RXD/TXD、TXC/RXC、ALOOP/DLOOP、ACTIVE 等信号 | 4 路模块 = 4 个 9600 串口 + 一组控制/状态 GPIO |
| 线路侧 | TIP/RING ×4，变压器、防护、继电器（`LINE13-CTRL`、`LINE24-CTRL` 控制环回切换） | 环回与线路切换需软件控继电器 |
| 其它外设 | 调试串口、2×RS232、2×RJ45、2×HDLC、BT/KZ/KFB 串口、温度传感器、8 位 LED、蜂鸣器、4G 模块座、RK3568 排座 | 多数尚未接软件 |

## 三、软件结构

Nios II 裸机（HAL），分层如下：

| 层 | 文件 | 职责 |
|---|---|---|
| BSP（自动生成） | `software/BertTest_bsp/` 下 `system.h`、`alt_sys_init.c`、`linker.x` | 外设基址、中断号、启动与内存布局 |
| 驱动层 | `drv_uart.c/h` | 7 路 UART（模块×4、PC、蓝牙、调试）+ 接收中断环形缓冲 |
| 驱动层 | `drv_fpga.c/h` | FPGA 本地总线寄存器读写 |
| 驱动层 | `drv_timer.c/h` | 1ms 系统定时器、毫秒时间戳与时间差计算 |
| 驱动层 | `drv_iic.c/h` | PIO 位翻转 I²C 主机（SCL=P1、SDA=P2） |
| 驱动层 | `si5351.c/h` | Si5351A 时钟配置：4 路 N×64k 输出 |
| 协议层 | `slip.c/h`、`serial_slip_cfg.c/h` | SLIP 成帧/解帧；模块参数下发帧与状态上报解析 |
| 公共层 | `logger.c/h`、`re_snprintf.c/h`、`cmdline.c/h` | 分级日志、精简 printf、调试命令行 |
| 通道层 | `xdsl_string.c/h` | 通道数据、参数下发、状态更新、计数清零、制式/模式/速率参数表 |
| 应用层 | `BER_Test.c/h`、`serial_menu.c` | 误码采样与 BER 统计、主循环；PC 全屏菜单（常开） |

运行流程：上电 → QSPI 加载 FPGA → Nios 程序搬到 RAM（45KB）运行 → 1ms 定时中断累加时间戳，UART 中断收字节 → 主循环轮询 `drv_uart_task()` 和 `bert_task_poll()`（每 500ms 轮一路读计数器）。

一次线路参数下发要同时作用于三处：

1. 模块本身：对应 9600 串口，按 SLIP 帧下发速率/主从/制式；
2. FPGA：写通道配置寄存器（速率档位、制式、主从、N×64）；
3. 线路时钟：把 N×64k 写入 Si5351A 对应输出。

第 3 条已接入：`xdsl_set_param()` 下发完模块参数后调 `si5351_set_freq()`；自适应模式暂定关闭该路时钟。

## 四、目录结构

```
.
├─ docs/                        SPEC、LOG、原理图、FPGA 寄存器描述、模块协议、器件资料
├─ software/
│  ├─ BertTest/source/          应用源码（本项目唯一维护区）
│  ├─ BertTest_bsp/             Nios II BSP（自动生成，不手改）
│  ├─ BertTest_download/        elf + sof → hex → jic 的打包与烧写材料
│  └─ BertTest/                 Nios II EDS 工程（Makefile、obj、elf、map）
├─ nios.sopcinfo                Qsys 系统快照（外设、地址、中断）
├─ AGENTS.md                    工作约定
└─ README.md
```

## 五、构建与烧写

工具链：Quartus Prime 18.1 Standard（`D:\study\SCM\Quartus`），Nios II EDS 随装。

1. **编译**：Nios II EDS 中先 Build `BertTest_bsp`，再 Build `BertTest`，产物 `software/BertTest/BertTest.elf`。
2. **调试**：JTAG 直接把 elf 下到 RAM 运行，改软件不必重烧 Flash。
3. **固化**：在 `software/BertTest_download` 用 Nios II Command Shell 执行 `Hex_Generation.sh`（`sof2flash` + `elf2flash` + `objcopy` 合成 hex），再 `quartus_cpf -c ConverJic_cfg.cof` 生成 `output/tester_4v4.jic`，JTAG 烧进 QSPI。

注意：`Hex_Generation.sh` 与 `ConverJic_cfg.cof` 里的文件名还是老工程的（`dmdslTestBoard.sof` / `dmslTestBoard.elf`），替换文件后要同步改名或改脚本。

## 六、当前状态

### 已完成

- Qsys 系统与 BSP 生成完毕，工程可编译（代码约 32KB，加数据约 41KB，剩约 5KB 给堆栈）。
- 7 路 UART 驱动：中断收字节、环形缓冲、轮询分发、阻塞发送。
- 1ms 系统定时器已独立为 `drv_timer`，提供毫秒时间戳与时间差计算。
- FPGA 本地总线寄存器读写（通道配置、误码/总比特/秒计数、清计数、BERT 使能）。
- 按线路同步状态自动开关各通道 BERT 计数。
- 按 1 秒窗口触发 BER 计算，每 500ms 轮询一路。
- SLIP 成帧/解帧，模块参数下发帧与状态上报解析。
- 模块配置串口按新板 4 路 1:1 映射，SLIP 在 CFG0~CFG3 四路串口上注册。
- PC 全屏菜单的按键处理重构为“字节→动作→功能函数”分发，菜单常开编译。
- 调试命令行：回车解析、空格分参、历史记录、方向键编辑。
- 分级日志输出到调试串口。
- I²C 主机驱动（PIO 位翻转，100kHz，标准读写、burst、repeated start）。
- Si5351A 驱动：固定 800MHz VCO + 分数分频，按 N×64k 配置 4 路输出；时钟随通道速率切换，自适应模式关闭该路输出。
- 通道配置与误码统计解耦：BER_Test 只做误码采样，通道数据/配置/状态归 xdsl_string。

### 未完成

- Si5351A 输出尚未上板用示波器验证；OE（OEB）仍由 FPGA 侧控制，软件不可控。
- `serial_slip_cfg_init()` 从未被调用，模块链路状态、自适应速率的回读链路是断的。
- 继电器环回、LED、蜂鸣器、温度采集、HDLC 均无软件支持。

### 已知问题（迁移遗留）

- `serial_slip_cfg.c` 有两条“变量赋值未使用”告警（`tparam`、`uwlogic_chan`），老代码遗留。
- FPGA 版本寄存器 0x24 手册里没有定义，软件未使用；64 位计数器分两次读，理论上存在撕裂风险。

### 待确认

- 新板的 Quartus 工程不在本机（不归软件侧维护），FPGA 寄存器行为以 `docs/测试底板FPGA寄存器描述.doc` 为准，每次软件改动前需对照。

## 七、文档索引

| 文档 | 用途 |
|---|---|
| `docs/SPEC.md` | 项目目标与验收标准（仍是老工程内容，待更新） |
| `docs/00076-zdcs-4l-test-v10.pdf` | 新板原理图 |
| `docs/测试底板FPGA寄存器描述.doc` | FPGA 本地总线寄存器定义 |
| `docs/低速远传模块测试工装通信协议V1.0.doc` | 模块串口配置协议 |
| `docs/模块资料/si5351a-b04552-gmr-20210303-Wd70bL86D.pdf` | Si5351A 数据手册 |
| `docs/模块资料/AN619.pdf` | Si5351 寄存器手动配置手册 |
| `docs/模块资料/` | Si5351A、PEF24624 等器件与模块原厂资料 |
| `docs/LOG.md` | 施工记录（待补） |
