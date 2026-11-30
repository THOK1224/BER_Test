/**
 *******************************************************************************
 * @file  cmdline.h
 * @brief 调试命令行：命令表结构与命令行状态
 *******************************************************************************
 */
#ifndef __CMD_LINE_H
#define  __CMD_LINE_H

#define CMD_BUF_SIZE 50
#define CMD_HISTORY_NUM 4

typedef void (pfcmdcallback)(void *paramt);
typedef enum
{
	menu_root =0, 
	menu_sub1, 
	menu_sub2,
	menu_max

}Emenu;


typedef struct
{
	int MenuID;
	int iparamNum;
	pfcmdcallback *ptproc;
	const char *pCmdName;
	const char *info;
	const char *Usedinfo;
	
}t_cmd;
typedef struct
{
	unsigned int dwCurMenuID;
	unsigned short dwpwrte;
	unsigned short uwinsert_pos;
	unsigned short uwHisIndex;
	unsigned short uwchr_status;
	char aucWriteBuf[CMD_BUF_SIZE];
	char aucHistoryCmd[CMD_HISTORY_NUM][CMD_BUF_SIZE];
	
}T_SerialCli;

/* 调试命令行初始化 */
void serial_cli_init(void);


#endif
