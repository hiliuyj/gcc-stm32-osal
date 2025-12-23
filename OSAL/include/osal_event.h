#ifndef  OSAL_EVENT_H
#define  OSAL_EVENT_H

#include "type.h"
#include "osal_timer.h"

typedef void (*pTaskInitFn)( uint8_t task_id ); 
typedef uint16_t (*pTaskEventHandlerFn)(uint8_t task_id,uint16_t task_event);

//任务链表
typedef struct OSALTaskREC
{
  struct  OSALTaskREC  *next;
  pTaskInitFn          pfnInit;				//任务初始化函数指针
  pTaskEventHandlerFn  pfnEventProcessor;	//任务事件处理函数指针
  uint8_t                taskID;				//任务ID
  uint8_t                taskPriority;		//任务优先级
  uint16_t               events;				//任务事件
} OsalTadkREC_t;

extern OsalTadkREC_t  *TaskActive;

extern void osal_start_system(void);
extern void osal_add_Task(	pTaskInitFn pfnInit,
                           	pTaskEventHandlerFn pfnEventProcessor,
                           	uint8_t taskPriority);
extern void osal_Task_init(void);
extern void osal_init_TaskHead(void);
extern OsalTadkREC_t *osalNextActiveTask(void);
extern OsalTadkREC_t *osalFindTask(uint8_t taskID);
extern uint8_t osal_set_event( uint8_t task_id, uint16_t event_flag );
extern uint8_t osal_clear_event( uint8_t task_id, uint16_t event_flag );

#endif
