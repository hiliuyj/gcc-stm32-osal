#ifndef OSAL_MSG_H 
#define OSAL_MSG_H

#include "osal.h"
#include "type.h"
#include "application.h"

#define OSAL_MSG_NEXT(msg_ptr) 	((osal_msg_hdr_t *) (msg_ptr) - 1)->next
#define OSAL_MSG_ID(msg_ptr) 	((osal_msg_hdr_t *) (msg_ptr) - 1)->dest_id

extern uint8_t * osal_msg_allocate( uint16_t len );
extern uint8_t osal_msg_deallocate( uint8_t *msg_ptr );
extern uint8_t osal_msg_send( uint8_t destination_task, uint8_t *msg_ptr );
extern uint8_t *osal_msg_receive( uint8_t task_id );
extern osal_event_hdr_t *osal_msg_find( uint8_t task_id, uint8_t event );
extern void osal_msg_enqueue( osal_msg_q_t *q_ptr, void *msg_ptr );
extern uint8_t osal_msg_enqueue_max( osal_msg_q_t *q_ptr, void *msg_ptr, uint8_t max );
extern void *osal_msg_dequeue( osal_msg_q_t *q_ptr );
extern void osal_msg_push( osal_msg_q_t *q_ptr, void *msg_ptr );
extern void osal_msg_extract( osal_msg_q_t *q_ptr, void *msg_ptr, void *prev_ptr );

#endif
