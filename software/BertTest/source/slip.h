/**
 *******************************************************************************
 * @file  slip.h
 * @brief SLIP 成帧/解帧接口
 *******************************************************************************
 */
#ifndef ___slip_frame_h_
#define ___slip_frame_h_
#include "drv_uart.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef void slip_frame_proc_cb_t(void *parg,const unsigned char *prxbuff,unsigned int dwrxlen);
typedef void pslip_upper_poll_cb_t(void *parg);

void slip_register(unsigned int dwdev,slip_frame_proc_cb_t *pslip_frame_proc,pslip_upper_poll_cb_t *pslip_upper_poll,void *parg);
void slip_transmit (unsigned int dwdev,unsigned char *ptxbuff,unsigned int dwlen);


#ifdef __cplusplus
}
#endif
#endif


