/**
 *******************************************************************************
 * @file  serial_menu.h
 * @brief PC 串口全屏菜单接口
 *******************************************************************************
 */
#ifndef __serial_menu__
#define __serial_menu__

void serial_menu_init(void);
void menu_line_update(unsigned short uwchan);
void line_adapt_status_print(unsigned short uwchan);

#endif
