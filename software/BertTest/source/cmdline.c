/**
 *******************************************************************************
 * @file  cmdline.c
 * @brief 调试串口命令行：命令表、按空格拆参、行编辑与历史记录
 * 说明: 从 UARTDEV_DBG 收字符，回车后分发到命令表
 *******************************************************************************
 */
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "cmdline.h"
#include "drv_uart.h"
#include "logger.h"

static void cmd_loger_proc(void *param);
static void cmd_loger_open(void *param);


#define ARRAY_SIZE(a) ((sizeof(a))/(sizeof((a)[0])))


static T_SerialCli tSerialCli = 
{ 
	.dwCurMenuID=menu_root, 
	.dwpwrte =0,
	.uwinsert_pos =0,
	.uwchr_status =0,
	.uwHisIndex =0
	

};
#define CMD_NULL ((void *)0)


static const char *pmenu_name[menu_max]={"root","xdsl","G9941"};
static const t_cmd cmdlist[] = {
#if G991_2_PARAM_DBG_EN
{menu_root,0,cmd_ghs_info_print,"ghs","get ghs local info","use: ghs"},
{menu_root,2,cmd_param_set,"set","set dsp reg","use: set [reg] [value]\r\n"},
{menu_root,0,cmd_param_reset,"rst","rst dsp param","use: rst [reg] \r\n"},
{menu_root,3,cmd_set_xdsl_param,"param","set param value","use: param [chan][mode][rate]\r\n"},
{menu_root,2,cmd_spi_read_test,"read","read dsp reg","use: read [chan][reg] \r\n"},
{menu_root,3,cmd_spi_write_test,"write","write dsp reg","use: write [chan][reg][value] \r\n"},

#endif

{menu_root,0,cmd_loger_proc,"log","set logger level","use: log [n]"},
{menu_root,0,cmd_loger_open,"@*","open logger",CMD_NULL}


};

#if 0
static void cd_cmd_proc(void *param)
{
	tSerialCli.dwCurMenuID = menu_root;
	LOG_PRINTF("\r\n<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);
	
}
static void menu_sub1_proc(void *param)
{
	tSerialCli.dwCurMenuID= menu_sub1;
	LOG_PRINTF("\r\n<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);
	
}
static void menu_sub2_proc(void *param)
{
	tSerialCli.dwCurMenuID = menu_sub2;
	LOG_PRINTF("\r\n<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);
	
}
#endif
/* ============================================================================
 *
 * 【第 1 层】内部工具函数区：日志级别命令
 *
 * ==========================================================================*/
static void cmd_loger_proc(void *param)
{
	log_set_level(LOG_DEBUG);
}
static void cmd_loger_open(void *param)
{
	log_set_level(LOG_INFO);
}

/* ============================================================================
 *
 * 【第 2 层】命令行处理区：命令解析与按键处理
 *
 * ==========================================================================*/
/**
 * @brief 解析一行命令：按空格拆成命令字和最多 5 个整数参数，查表分发
 */
static void SerialCli_ProcCmd(T_SerialCli *pserialcli)
{
	 char *pchr;
	 char *pchrtmp;
	 char *pcmd;
	 char *endptr;
	 int  iparam[5];
	 int  iparamNum =0;
	 int i;
	 int index =1;
	 
	pcmd = pserialcli->aucWriteBuf;
	pchr =strchr(pserialcli->aucWriteBuf,' ');
	if(pchr!=NULL)
	{
		*pchr =0;
		pchr++;// 跳过空格
	}

	while(pchr && (*pchr!=0))
	{
		 pchrtmp =strchr(pchr,' ');
		 if(pchrtmp)
		 {
		 	 *pchrtmp =0;
			 // iparam[iparamNum++] =atoi(pchr);
			 iparam[iparamNum++] = strtol(pchr,&endptr,0);
			
			  do
			  {
			  	++pchrtmp;
			  }while((*pchrtmp==' ') && (*pchrtmp!=0));// 跳过空格
		  	
			  pchr = pchrtmp;
		 }
		 else// 没有空格，说明是最后一个参数
	 	{
			if(*pchr!=0)
			{
				//iparam[iparamNum++] =atoi(pchr);
				iparam[iparamNum++] = strtol(pchr,&endptr,0);
			}
			break;
	 	}

		if(iparamNum>=5)
			break;
	}
						 
	for(i =0;i<ARRAY_SIZE(cmdlist);i++)
	{
		if(pserialcli->dwCurMenuID !=cmdlist[i].MenuID)
			continue;
		
		if(!strcasecmp(cmdlist[i].pCmdName,pcmd))
		{
			if(iparamNum < cmdlist[i].iparamNum)// 参数个数不足
			{
				if(cmdlist[i].Usedinfo)
				LOG_PRINTF("\r\n%s\r\n",cmdlist[i].Usedinfo);
			}
			else
			{
				if(cmdlist[i].ptproc)
				{
					cmdlist[i].ptproc(iparam);
				}
			}
			return ;
		}
		
	}

	// 命令未找到，打印命令列表
	LOG_PRINTF("\r\n\r\n*************** %s menu **********************\r\n",pmenu_name[tSerialCli.dwCurMenuID]);
	  
	for(i =0;i<ARRAY_SIZE(cmdlist);i++)
	{
		if(pserialcli->dwCurMenuID ==cmdlist[i].MenuID)
		{
			LOG_PRINTF("\r\n\t(%d)  %s  * %s *",index++,cmdlist[i].pCmdName,cmdlist[i].info);
		}		
	}
	LOG_PRINTF("\r\n\r\n******************** end **********************\r\n");		 
	pserialcli->uwHisIndex =0;
}
/**
 * @brief 逐字节处理按键：行编辑、历史命令、方向键
 * 按键序列：上 1b 5b 41 / 下 1b 5b 42 / 右 1b 5b 43 / 左 1b 5b 44
 */
static void  SerialCli_ProcChr (void *parg,unsigned char chr)
{
	unsigned short index;
  
   // 方向键先缓存 ESC 序列

	  if (chr == 0x1b)
	  {
		  tSerialCli.uwchr_status = 0x1b;
		  return;
	  }
	  else if(0x1b==tSerialCli.uwchr_status)
	  {   
		   if (chr == 0x5b)
		  {
			 tSerialCli.uwchr_status = 0x5b;
			  return;
		  }
		   tSerialCli.uwchr_status = 0x00;
	  }
	  else if(0x5b==tSerialCli.uwchr_status)
	  {
		  tSerialCli.uwchr_status = 0x00;
		  if (chr == 0x41)// 上键
		  {
			   if(tSerialCli.uwHisIndex>0)
			   {
				  tSerialCli.uwHisIndex--;
			   }
			   else
			  {
				  tSerialCli.uwHisIndex = CMD_HISTORY_NUM-1;
			  }
			   memcpy(tSerialCli.aucWriteBuf,&tSerialCli.aucHistoryCmd[tSerialCli.uwHisIndex],CMD_BUF_SIZE);
			   tSerialCli.dwpwrte = strlen(tSerialCli.aucWriteBuf);
			   tSerialCli.uwinsert_pos = tSerialCli.dwpwrte;
			   tSerialCli.aucWriteBuf[CMD_BUF_SIZE-1] =0;
			   LOG_PRINTF("\x1b[2K\r<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);
			   LOG_PRINTF("%s",tSerialCli.aucWriteBuf);		   
			  
			   return;
		  }
		  else if (chr == 0x42) // 下键
		  {
			   if(tSerialCli.uwHisIndex <(CMD_HISTORY_NUM-1))
			   {
				  tSerialCli.uwHisIndex++;
			   }
			   else
			  {
				  tSerialCli.uwHisIndex = 0;
			  }
			   memcpy(tSerialCli.aucWriteBuf,&tSerialCli.aucHistoryCmd[tSerialCli.uwHisIndex],CMD_BUF_SIZE);
			   tSerialCli.dwpwrte = strlen(tSerialCli.aucWriteBuf);
			   tSerialCli.uwinsert_pos = tSerialCli.dwpwrte;
			   tSerialCli.aucWriteBuf[CMD_BUF_SIZE-1] =0;
			   LOG_PRINTF("\x1b[2K\r<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);
			   LOG_PRINTF("%s",tSerialCli.aucWriteBuf);		   
			  return;
		  }
		  else if (chr == 0x43) // 右移光标
		  {
			  if(tSerialCli.uwinsert_pos < tSerialCli.dwpwrte)
			  {
				   LOG_PRINTF("%c",tSerialCli.aucWriteBuf[tSerialCli.uwinsert_pos]);
				  tSerialCli.uwinsert_pos++;
			  }
			  return;
		  }
		  else if (chr == 0x44) // 左移光标
		  {
			   if (tSerialCli.uwinsert_pos)
			  {
				  LOG_PRINTF("\b");
				 tSerialCli.uwinsert_pos--;
			  }
			   return;
		  }
	  }

   // 退格：删除光标前一个字符
   if((chr == 0x7f) || (chr == 0x08))
   {
		  if((tSerialCli.dwpwrte==0) && (tSerialCli.uwinsert_pos==0))
		  {
			  return ;
		  }

		  if(tSerialCli.uwinsert_pos< tSerialCli.dwpwrte)
		  {
			  //LOG_PRINTF("\r\nremove:%c",tSerialCli.aucWriteBuf[tSerialCli.uwinsert_pos]);
			  for(index =(tSerialCli.uwinsert_pos-1);index<(tSerialCli.dwpwrte-1);index++)
			  {
				  tSerialCli.aucWriteBuf[index]= tSerialCli.aucWriteBuf[index+1]; 
			  }
			  if(tSerialCli.uwinsert_pos)
			  tSerialCli.uwinsert_pos--;

			  tSerialCli.dwpwrte--;
			  tSerialCli.aucWriteBuf[tSerialCli.dwpwrte] =0;

			   LOG_PRINTF("\b%s  \b", &tSerialCli.aucWriteBuf[tSerialCli.uwinsert_pos]);
			  for (index = tSerialCli.uwinsert_pos; index <= tSerialCli.dwpwrte; index++)
				  LOG_PRINTF("\b");    
		  }
	  else
	  {
		  tSerialCli.uwinsert_pos--;
		  tSerialCli.dwpwrte--;
		  tSerialCli.aucWriteBuf[tSerialCli.dwpwrte]=0; 	  
		  LOG_PRINTF("\b \b");
			  
	  }
	  return ;
   }

   if((chr == '\r') || (chr == '\n'))
   {
	   if(tSerialCli.dwpwrte ==0)
	   {
		  tSerialCli.uwinsert_pos =0;
		   if(tSerialCli.dwCurMenuID <menu_max)
		   LOG_PRINTF("\r\n<%s>:",pmenu_name[tSerialCli.dwCurMenuID]);			   
	   }
	   else
	   {
		  tSerialCli.aucWriteBuf[tSerialCli.dwpwrte]=0;
		  
		   memcpy(&tSerialCli.aucHistoryCmd[tSerialCli.uwHisIndex],tSerialCli.aucWriteBuf,CMD_BUF_SIZE);

		   SerialCli_ProcCmd(&tSerialCli);
		   tSerialCli.dwpwrte =0;
		   tSerialCli.uwinsert_pos =0;
		   tSerialCli.uwHisIndex++;
		   if(tSerialCli.uwHisIndex >=CMD_HISTORY_NUM)
			  tSerialCli.uwHisIndex =0;
			  
	   }
   }
  
   else
   {
	  // 在光标处插入，后续字符后移
	  if(tSerialCli.uwinsert_pos< tSerialCli.dwpwrte)
	  {
		  // 后移腾出插入位置 
		  for(index =tSerialCli.dwpwrte;index>tSerialCli.uwinsert_pos;index--)
		  {
			  if(index<CMD_BUF_SIZE)
			  tSerialCli.aucWriteBuf[index]= tSerialCli.aucWriteBuf[index-1]; 
		  }
		  
		  tSerialCli.aucWriteBuf[tSerialCli.uwinsert_pos]=chr;
		  
		   if(tSerialCli.dwpwrte<(CMD_BUF_SIZE-1))
		   {
			  tSerialCli.dwpwrte++;
		   }
		   tSerialCli.aucWriteBuf[tSerialCli.dwpwrte] = 0;
  
		  LOG_PRINTF("%s",&tSerialCli.aucWriteBuf[tSerialCli.uwinsert_pos]); 
		  tSerialCli.uwinsert_pos++;
		  
			// 光标移回输入末尾
			  for (index= tSerialCli.uwinsert_pos; index < tSerialCli.dwpwrte; index++)
				  LOG_PRINTF("\b");
		  
	  }
	  else
	  {
		   tSerialCli.aucWriteBuf[tSerialCli.dwpwrte]=chr;
			if(tSerialCli.dwpwrte<(CMD_BUF_SIZE-1))
		   {
			  tSerialCli.dwpwrte++;
		   }
			tSerialCli.uwinsert_pos =tSerialCli.dwpwrte; 
			LOG_PRINTF("%c",chr);// 回显
	  }

   }


}

/* ============================================================================
 *
 * 【第 3 层】对外接口区：命令行注册
 *
 * ==========================================================================*/
/**
 * @brief 注册调试串口的命令行回调
 */
  void serial_cli_init(void)
 {
	 tSerialCli.dwCurMenuID = menu_root;
 	 tSerialCli.dwpwrte =0;
	 tSerialCli.uwinsert_pos =0;
	 tSerialCli.uwchr_status =0;
	 tSerialCli.uwHisIndex =0;
	 drv_uart_register(UARTDEV_DBG,SerialCli_ProcChr,0,&tSerialCli);
	 
 }

