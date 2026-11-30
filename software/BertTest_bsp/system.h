/*
 * system.h - SOPC Builder system and BSP software package information
 *
 * Machine generated for CPU 'cpu' in SOPC Builder design 'nios'
 * SOPC Builder design path: ../../nios.sopcinfo
 *
 * Generated: Thu Nov 26 10:18:53 CST 2026
 *
 * 注意: 本文件由 BSP 自动生成，手改会在重新生成时丢失；下面的中文说明是本工程补充的
 */

/*
 * DO NOT MODIFY THIS FILE
 *
 * Changing this file will have subtle consequences
 * which will almost certainly lead to a nonfunctioning
 * system. If you do modify this file, be aware that your
 * changes will be overwritten and lost when this file
 * is generated again.
 *
 * DO NOT MODIFY THIS FILE
 */

/*
 * License Agreement
 *
 * Copyright (c) 2008
 * Altera Corporation, San Jose, California, USA.
 * All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 * This agreement shall be governed in all respects by the laws of the State
 * of California and by the laws of the United States of America.
 */

#ifndef __SYSTEM_H_
#define __SYSTEM_H_

/* Include definitions from linker script generator */
#include "linker.h"


/*
 * CPU configuration（软核配置）
 *
 * Nios II/f 内核，65.536MHz；复位入口在 EPCS，程序运行在片内 RAM
 */

#define ALT_CPU_ARCHITECTURE "altera_nios2_gen2"
#define ALT_CPU_BIG_ENDIAN 0
#define ALT_CPU_BREAK_ADDR 0x01021820
#define ALT_CPU_CPU_ARCH_NIOS2_R1
#define ALT_CPU_CPU_FREQ 65536000u
#define ALT_CPU_CPU_ID_SIZE 1
#define ALT_CPU_CPU_ID_VALUE 0x00000000
#define ALT_CPU_CPU_IMPLEMENTATION "fast"
#define ALT_CPU_DATA_ADDR_WIDTH 0x19
#define ALT_CPU_DCACHE_LINE_SIZE 0
#define ALT_CPU_DCACHE_LINE_SIZE_LOG2 0
#define ALT_CPU_DCACHE_SIZE 0
#define ALT_CPU_EXCEPTION_ADDR 0x01010020
#define ALT_CPU_FLASH_ACCELERATOR_LINES 0
#define ALT_CPU_FLASH_ACCELERATOR_LINE_SIZE 0
#define ALT_CPU_FLUSHDA_SUPPORTED
#define ALT_CPU_FREQ 65536000
#define ALT_CPU_HARDWARE_DIVIDE_PRESENT 0
#define ALT_CPU_HARDWARE_MULTIPLY_PRESENT 1
#define ALT_CPU_HARDWARE_MULX_PRESENT 0
#define ALT_CPU_HAS_DEBUG_CORE 1
#define ALT_CPU_HAS_DEBUG_STUB
#define ALT_CPU_HAS_EXTRA_EXCEPTION_INFO
#define ALT_CPU_HAS_ILLEGAL_INSTRUCTION_EXCEPTION
#define ALT_CPU_HAS_JMPI_INSTRUCTION
#define ALT_CPU_ICACHE_LINE_SIZE 32
#define ALT_CPU_ICACHE_LINE_SIZE_LOG2 5
#define ALT_CPU_ICACHE_SIZE 512
#define ALT_CPU_INST_ADDR_WIDTH 0x19
#define ALT_CPU_NAME "cpu"
#define ALT_CPU_NUM_OF_SHADOW_REG_SETS 0
#define ALT_CPU_OCI_VERSION 1
#define ALT_CPU_RESET_ADDR 0x00800000


/*
 * CPU configuration (with legacy prefix - don't use these anymore)
 *
 * CPU configuration（旧版前缀宏，内容与上面一致，新代码不要用）
 */

#define NIOS2_BIG_ENDIAN 0
#define NIOS2_BREAK_ADDR 0x01021820
#define NIOS2_CPU_ARCH_NIOS2_R1
#define NIOS2_CPU_FREQ 65536000u
#define NIOS2_CPU_ID_SIZE 1
#define NIOS2_CPU_ID_VALUE 0x00000000
#define NIOS2_CPU_IMPLEMENTATION "fast"
#define NIOS2_DATA_ADDR_WIDTH 0x19
#define NIOS2_DCACHE_LINE_SIZE 0
#define NIOS2_DCACHE_LINE_SIZE_LOG2 0
#define NIOS2_DCACHE_SIZE 0
#define NIOS2_EXCEPTION_ADDR 0x01010020
#define NIOS2_FLASH_ACCELERATOR_LINES 0
#define NIOS2_FLASH_ACCELERATOR_LINE_SIZE 0
#define NIOS2_FLUSHDA_SUPPORTED
#define NIOS2_HARDWARE_DIVIDE_PRESENT 0
#define NIOS2_HARDWARE_MULTIPLY_PRESENT 1
#define NIOS2_HARDWARE_MULX_PRESENT 0
#define NIOS2_HAS_DEBUG_CORE 1
#define NIOS2_HAS_DEBUG_STUB
#define NIOS2_HAS_EXTRA_EXCEPTION_INFO
#define NIOS2_HAS_ILLEGAL_INSTRUCTION_EXCEPTION
#define NIOS2_HAS_JMPI_INSTRUCTION
#define NIOS2_ICACHE_LINE_SIZE 32
#define NIOS2_ICACHE_LINE_SIZE_LOG2 5
#define NIOS2_ICACHE_SIZE 512
#define NIOS2_INST_ADDR_WIDTH 0x19
#define NIOS2_NUM_OF_SHADOW_REG_SETS 0
#define NIOS2_OCI_VERSION 1
#define NIOS2_RESET_ADDR 0x00800000


/*
 * Define for each module class mastered by the CPU
 *
 * 本系统用到的外设 IP 类型（定时器、UART、PIO、片内 RAM、EPCS、本地总线）
 */

#define __ALTERA_AVALON_ONCHIP_MEMORY2
#define __ALTERA_AVALON_PIO
#define __ALTERA_AVALON_TIMER
#define __ALTERA_AVALON_UART
#define __ALTERA_NIOS2_GEN2
#define __AVALON_LOCAL_BUS
#define __INTEL_GENERIC_SERIAL_FLASH_INTERFACE_TOP


/*
 * System configuration
 *
 * 系统级配置：器件系列 Cyclone 10 LP、增强型中断控制器，stdin/stdout/stderr 指向 uart_dbg
 */

#define ALT_DEVICE_FAMILY "Cyclone 10 LP"
#define ALT_ENHANCED_INTERRUPT_API_PRESENT
#define ALT_IRQ_BASE NULL
#define ALT_LOG_PORT "/dev/null"
#define ALT_LOG_PORT_BASE 0x0
#define ALT_LOG_PORT_DEV null
#define ALT_LOG_PORT_TYPE ""
#define ALT_NUM_EXTERNAL_INTERRUPT_CONTROLLERS 0
#define ALT_NUM_INTERNAL_INTERRUPT_CONTROLLERS 1
#define ALT_NUM_INTERRUPT_CONTROLLERS 1
#define ALT_STDERR "/dev/uart_dbg"
#define ALT_STDERR_BASE 0x1022280
#define ALT_STDERR_DEV uart_dbg
#define ALT_STDERR_IS_UART
#define ALT_STDERR_PRESENT
#define ALT_STDERR_TYPE "altera_avalon_uart"
#define ALT_STDIN "/dev/uart_dbg"
#define ALT_STDIN_BASE 0x1022280
#define ALT_STDIN_DEV uart_dbg
#define ALT_STDIN_IS_UART
#define ALT_STDIN_PRESENT
#define ALT_STDIN_TYPE "altera_avalon_uart"
#define ALT_STDOUT "/dev/uart_dbg"
#define ALT_STDOUT_BASE 0x1022280
#define ALT_STDOUT_DEV uart_dbg
#define ALT_STDOUT_IS_UART
#define ALT_STDOUT_PRESENT
#define ALT_STDOUT_TYPE "altera_avalon_uart"
#define ALT_SYSTEM_NAME "nios"


/*
 * epcs_flash_inf_avl_csr configuration
 *
 * 配置 Flash 控制器寄存器（EPCS/QSPI 控制）
 */

#define ALT_MODULE_CLASS_epcs_flash_inf_avl_csr intel_generic_serial_flash_interface_top
#define EPCS_FLASH_INF_AVL_CSR_BASE 0x1022100
#define EPCS_FLASH_INF_AVL_CSR_IRQ -1
#define EPCS_FLASH_INF_AVL_CSR_IRQ_INTERRUPT_CONTROLLER_ID -1
#define EPCS_FLASH_INF_AVL_CSR_NAME "/dev/epcs_flash_inf_avl_csr"
#define EPCS_FLASH_INF_AVL_CSR_SPAN 256
#define EPCS_FLASH_INF_AVL_CSR_TYPE "intel_generic_serial_flash_interface_top"


/*
 * epcs_flash_inf_avl_mem configuration
 *
 * 配置 Flash 存储映射，上电从这里加载 FPGA 配置和 Nios 程序
 */

#define ALT_MODULE_CLASS_epcs_flash_inf_avl_mem intel_generic_serial_flash_interface_top
#define EPCS_FLASH_INF_AVL_MEM_BASE 0x800000
#define EPCS_FLASH_INF_AVL_MEM_IRQ -1
#define EPCS_FLASH_INF_AVL_MEM_IRQ_INTERRUPT_CONTROLLER_ID -1
#define EPCS_FLASH_INF_AVL_MEM_NAME "/dev/epcs_flash_inf_avl_mem"
#define EPCS_FLASH_INF_AVL_MEM_SPAN 8388608
#define EPCS_FLASH_INF_AVL_MEM_TYPE "intel_generic_serial_flash_interface_top"


/*
 * fpga_local_bus configuration
 *
 * 自定义 Avalon 从设备，软件通过它读写 FPGA 内部寄存器（4KB 窗口，基址 0x1020000）
 */

#define ALT_MODULE_CLASS_fpga_local_bus avalon_local_bus
#define FPGA_LOCAL_BUS_BASE 0x1020000
#define FPGA_LOCAL_BUS_IRQ -1
#define FPGA_LOCAL_BUS_IRQ_INTERRUPT_CONTROLLER_ID -1
#define FPGA_LOCAL_BUS_NAME "/dev/fpga_local_bus"
#define FPGA_LOCAL_BUS_SPAN 4096
#define FPGA_LOCAL_BUS_TYPE "avalon_local_bus"


/*
 * hal configuration
 *
 * HAL 裁剪配置：无系统定时器、最多 4 个文件描述符
 */

#define ALT_INCLUDE_INSTRUCTION_RELATED_EXCEPTION_API
#define ALT_MAX_FD 4
#define ALT_SYS_CLK none
#define ALT_TIMESTAMP_CLK none


/*
 * iic_clk configuration
 *
 * I2C 时钟线（PIO 输出），接 Si5351A 和温度传感器的 SCL
 */

#define ALT_MODULE_CLASS_iic_clk altera_avalon_pio
#define IIC_CLK_BASE 0x1022310
#define IIC_CLK_BIT_CLEARING_EDGE_REGISTER 0
#define IIC_CLK_BIT_MODIFYING_OUTPUT_REGISTER 0
#define IIC_CLK_CAPTURE 0
#define IIC_CLK_DATA_WIDTH 1
#define IIC_CLK_DO_TEST_BENCH_WIRING 0
#define IIC_CLK_DRIVEN_SIM_VALUE 0
#define IIC_CLK_EDGE_TYPE "NONE"
#define IIC_CLK_FREQ 65536000
#define IIC_CLK_HAS_IN 0
#define IIC_CLK_HAS_OUT 1
#define IIC_CLK_HAS_TRI 0
#define IIC_CLK_IRQ -1
#define IIC_CLK_IRQ_INTERRUPT_CONTROLLER_ID -1
#define IIC_CLK_IRQ_TYPE "NONE"
#define IIC_CLK_NAME "/dev/iic_clk"
#define IIC_CLK_RESET_VALUE 0
#define IIC_CLK_SPAN 16
#define IIC_CLK_TYPE "altera_avalon_pio"


/*
 * iic_sda configuration
 *
 * I2C 数据线（PIO 双向），接 Si5351A 和温度传感器的 SDA
 */

#define ALT_MODULE_CLASS_iic_sda altera_avalon_pio
#define IIC_SDA_BASE 0x1022300
#define IIC_SDA_BIT_CLEARING_EDGE_REGISTER 0
#define IIC_SDA_BIT_MODIFYING_OUTPUT_REGISTER 0
#define IIC_SDA_CAPTURE 0
#define IIC_SDA_DATA_WIDTH 1
#define IIC_SDA_DO_TEST_BENCH_WIRING 0
#define IIC_SDA_DRIVEN_SIM_VALUE 0
#define IIC_SDA_EDGE_TYPE "NONE"
#define IIC_SDA_FREQ 65536000
#define IIC_SDA_HAS_IN 0
#define IIC_SDA_HAS_OUT 0
#define IIC_SDA_HAS_TRI 1
#define IIC_SDA_IRQ -1
#define IIC_SDA_IRQ_INTERRUPT_CONTROLLER_ID -1
#define IIC_SDA_IRQ_TYPE "NONE"
#define IIC_SDA_NAME "/dev/iic_sda"
#define IIC_SDA_RESET_VALUE 0
#define IIC_SDA_SPAN 16
#define IIC_SDA_TYPE "altera_avalon_pio"


/*
 * led configuration
 *
 * 8 位 LED 输出（具体对应关系由 FPGA 顶层决定）
 */

#define ALT_MODULE_CLASS_led altera_avalon_pio
#define LED_BASE 0x1022320
#define LED_BIT_CLEARING_EDGE_REGISTER 0
#define LED_BIT_MODIFYING_OUTPUT_REGISTER 0
#define LED_CAPTURE 0
#define LED_DATA_WIDTH 8
#define LED_DO_TEST_BENCH_WIRING 0
#define LED_DRIVEN_SIM_VALUE 0
#define LED_EDGE_TYPE "NONE"
#define LED_FREQ 65536000
#define LED_HAS_IN 0
#define LED_HAS_OUT 1
#define LED_HAS_TRI 0
#define LED_IRQ -1
#define LED_IRQ_INTERRUPT_CONTROLLER_ID -1
#define LED_IRQ_TYPE "NONE"
#define LED_NAME "/dev/led"
#define LED_RESET_VALUE 0
#define LED_SPAN 16
#define LED_TYPE "altera_avalon_pio"


/*
 * ram configuration
 *
 * 片内 RAM 45KB，程序和变量都在这里运行
 */

#define ALT_MODULE_CLASS_ram altera_avalon_onchip_memory2
#define RAM_ALLOW_IN_SYSTEM_MEMORY_CONTENT_EDITOR 0
#define RAM_ALLOW_MRAM_SIM_CONTENTS_ONLY_FILE 0
#define RAM_BASE 0x1010000
#define RAM_CONTENTS_INFO ""
#define RAM_DUAL_PORT 0
#define RAM_GUI_RAM_BLOCK_TYPE "AUTO"
#define RAM_INIT_CONTENTS_FILE "nios_ram"
#define RAM_INIT_MEM_CONTENT 1
#define RAM_INSTANCE_ID "NONE"
#define RAM_IRQ -1
#define RAM_IRQ_INTERRUPT_CONTROLLER_ID -1
#define RAM_NAME "/dev/ram"
#define RAM_NON_DEFAULT_INIT_FILE_ENABLED 0
#define RAM_RAM_BLOCK_TYPE "AUTO"
#define RAM_READ_DURING_WRITE_MODE "DONT_CARE"
#define RAM_SINGLE_CLOCK_OP 0
#define RAM_SIZE_MULTIPLE 1
#define RAM_SIZE_VALUE 45056
#define RAM_SPAN 45056
#define RAM_TYPE "altera_avalon_onchip_memory2"
#define RAM_WRITABLE 1


/*
 * timer configuration
 *
 * 1ms 系统定时器，中断号 1，用于系统时间戳
 */

#define ALT_MODULE_CLASS_timer altera_avalon_timer
#define TIMER_ALWAYS_RUN 0
#define TIMER_BASE 0x10222c0
#define TIMER_COUNTER_SIZE 32
#define TIMER_FIXED_PERIOD 1
#define TIMER_FREQ 65536000
#define TIMER_IRQ 1
#define TIMER_IRQ_INTERRUPT_CONTROLLER_ID 0
#define TIMER_LOAD_VALUE 65535
#define TIMER_MULT 0.001
#define TIMER_NAME "/dev/timer"
#define TIMER_PERIOD 1
#define TIMER_PERIOD_UNITS "ms"
#define TIMER_RESET_OUTPUT 0
#define TIMER_SNAPSHOT 1
#define TIMER_SPAN 32
#define TIMER_TICKS_PER_SEC 1000
#define TIMER_TIMEOUT_PULSE_OUTPUT 0
#define TIMER_TYPE "altera_avalon_timer"


/*
 * uart0 configuration
 *
 * 模块 1 管理串口，9600 8N1，中断号 2
 */

#define ALT_MODULE_CLASS_uart0 altera_avalon_uart
#define UART0_BASE 0x10222e0
#define UART0_BAUD 9600
#define UART0_DATA_BITS 8
#define UART0_FIXED_BAUD 0
#define UART0_FREQ 65536000
#define UART0_IRQ 2
#define UART0_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART0_NAME "/dev/uart0"
#define UART0_PARITY 'N'
#define UART0_SIM_CHAR_STREAM ""
#define UART0_SIM_TRUE_BAUD 0
#define UART0_SPAN 32
#define UART0_STOP_BITS 1
#define UART0_SYNC_REG_DEPTH 2
#define UART0_TYPE "altera_avalon_uart"
#define UART0_USE_CTS_RTS 0
#define UART0_USE_EOP_REGISTER 0


/*
 * uart1 configuration
 *
 * 模块 2 管理串口，9600 8N1，中断号 3
 */

#define ALT_MODULE_CLASS_uart1 altera_avalon_uart
#define UART1_BASE 0x10222a0
#define UART1_BAUD 9600
#define UART1_DATA_BITS 8
#define UART1_FIXED_BAUD 0
#define UART1_FREQ 65536000
#define UART1_IRQ 3
#define UART1_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART1_NAME "/dev/uart1"
#define UART1_PARITY 'N'
#define UART1_SIM_CHAR_STREAM ""
#define UART1_SIM_TRUE_BAUD 0
#define UART1_SPAN 32
#define UART1_STOP_BITS 1
#define UART1_SYNC_REG_DEPTH 2
#define UART1_TYPE "altera_avalon_uart"
#define UART1_USE_CTS_RTS 0
#define UART1_USE_EOP_REGISTER 0


/*
 * uart2 configuration
 *
 * 模块 3 管理串口，9600 8N1，中断号 5
 */

#define ALT_MODULE_CLASS_uart2 altera_avalon_uart
#define UART2_BASE 0x1022260
#define UART2_BAUD 9600
#define UART2_DATA_BITS 8
#define UART2_FIXED_BAUD 0
#define UART2_FREQ 65536000
#define UART2_IRQ 5
#define UART2_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART2_NAME "/dev/uart2"
#define UART2_PARITY 'N'
#define UART2_SIM_CHAR_STREAM ""
#define UART2_SIM_TRUE_BAUD 0
#define UART2_SPAN 32
#define UART2_STOP_BITS 1
#define UART2_SYNC_REG_DEPTH 2
#define UART2_TYPE "altera_avalon_uart"
#define UART2_USE_CTS_RTS 0
#define UART2_USE_EOP_REGISTER 0


/*
 * uart3 configuration
 *
 * 模块 4 管理串口，9600 8N1，中断号 6
 */

#define ALT_MODULE_CLASS_uart3 altera_avalon_uart
#define UART3_BASE 0x1022240
#define UART3_BAUD 9600
#define UART3_DATA_BITS 8
#define UART3_FIXED_BAUD 0
#define UART3_FREQ 65536000
#define UART3_IRQ 6
#define UART3_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART3_NAME "/dev/uart3"
#define UART3_PARITY 'N'
#define UART3_SIM_CHAR_STREAM ""
#define UART3_SIM_TRUE_BAUD 0
#define UART3_SPAN 32
#define UART3_STOP_BITS 1
#define UART3_SYNC_REG_DEPTH 2
#define UART3_TYPE "altera_avalon_uart"
#define UART3_USE_CTS_RTS 0
#define UART3_USE_EOP_REGISTER 0


/*
 * uart_blt configuration
 *
 * BLT 串口，中断号 7（驱动里把波特率改成 115200）
 */

#define ALT_MODULE_CLASS_uart_blt altera_avalon_uart
#define UART_BLT_BASE 0x1022220
#define UART_BLT_BAUD 9600
#define UART_BLT_DATA_BITS 8
#define UART_BLT_FIXED_BAUD 0
#define UART_BLT_FREQ 65536000
#define UART_BLT_IRQ 7
#define UART_BLT_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART_BLT_NAME "/dev/uart_blt"
#define UART_BLT_PARITY 'N'
#define UART_BLT_SIM_CHAR_STREAM ""
#define UART_BLT_SIM_TRUE_BAUD 0
#define UART_BLT_SPAN 32
#define UART_BLT_STOP_BITS 1
#define UART_BLT_SYNC_REG_DEPTH 2
#define UART_BLT_TYPE "altera_avalon_uart"
#define UART_BLT_USE_CTS_RTS 0
#define UART_BLT_USE_EOP_REGISTER 0


/*
 * uart_dbg configuration
 *
 * 调试串口，115200 固定，中断号 4，同时作为 stdin/stdout/stderr
 */

#define ALT_MODULE_CLASS_uart_dbg altera_avalon_uart
#define UART_DBG_BASE 0x1022280
#define UART_DBG_BAUD 115200
#define UART_DBG_DATA_BITS 8
#define UART_DBG_FIXED_BAUD 1
#define UART_DBG_FREQ 65536000
#define UART_DBG_IRQ 4
#define UART_DBG_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART_DBG_NAME "/dev/uart_dbg"
#define UART_DBG_PARITY 'N'
#define UART_DBG_SIM_CHAR_STREAM ""
#define UART_DBG_SIM_TRUE_BAUD 0
#define UART_DBG_SPAN 32
#define UART_DBG_STOP_BITS 1
#define UART_DBG_SYNC_REG_DEPTH 2
#define UART_DBG_TYPE "altera_avalon_uart"
#define UART_DBG_USE_CTS_RTS 0
#define UART_DBG_USE_EOP_REGISTER 0


/*
 * uart_pc configuration
 *
 * PC 串口，中断号 8（BSP 标 9600，驱动里改成 115200）
 */

#define ALT_MODULE_CLASS_uart_pc altera_avalon_uart
#define UART_PC_BASE 0x1022200
#define UART_PC_BAUD 9600
#define UART_PC_DATA_BITS 8
#define UART_PC_FIXED_BAUD 0
#define UART_PC_FREQ 65536000
#define UART_PC_IRQ 8
#define UART_PC_IRQ_INTERRUPT_CONTROLLER_ID 0
#define UART_PC_NAME "/dev/uart_pc"
#define UART_PC_PARITY 'N'
#define UART_PC_SIM_CHAR_STREAM ""
#define UART_PC_SIM_TRUE_BAUD 0
#define UART_PC_SPAN 32
#define UART_PC_STOP_BITS 1
#define UART_PC_SYNC_REG_DEPTH 2
#define UART_PC_TYPE "altera_avalon_uart"
#define UART_PC_USE_CTS_RTS 0
#define UART_PC_USE_EOP_REGISTER 0

#endif /* __SYSTEM_H_ */
