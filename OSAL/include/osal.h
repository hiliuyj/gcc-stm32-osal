#ifndef OSAL_H
#define OSAL_H

#include "type.h"

typedef struct
{
  void   *next;
  uint16_t len;
  uint8_t  dest_id;
} osal_msg_hdr_t;

typedef struct
{
  uint8_t event;
  uint8_t status;
} osal_event_hdr_t;

typedef struct
{
  osal_event_hdr_t hdr; 
  uint8_t* Data_t;
} osal_sys_msg_t;					//默认系统消息结构体

typedef void *osal_msg_q_t;

extern osal_msg_q_t osal_qHead;
extern uint8_t tasksCnt;				//任务数量统计

extern uint8_t osal_init_system( void );
int osal_strlen( char *pString );
void *osal_memcpy( void *dst, const void *src, unsigned int len );
void *osal_revmemcpy( void *dst, const void *src, unsigned int len );
void *osal_memdup( const void *src, unsigned int len );
uint8_t osal_memcmp( const void *src1, const void *src2, unsigned int len );
void *osal_memset( void *dest, uint8_t value, int len );

#endif
