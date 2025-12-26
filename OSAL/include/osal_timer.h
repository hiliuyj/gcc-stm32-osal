#ifndef OSAL_TIMER_H
#define OSAL_TIMER_H

#include "type.h"
#include "timer.h"

typedef struct
{
  void   *next;
  uint16_t timeout;           //定时时间，每过一个系统时钟会自减
  uint16_t event_flag;        //定时事件，定时时间减完产生任务事件
  uint8_t  task_id;           //响应的任务ID
  uint16_t reloadTimeout;     //重装定时时间
} osalTimerRec_t;           //任务定时器，链表结构

// 静态定时器结构
typedef struct
{
  uint8_t task_id;           // 任务ID
  uint16_t event_flag;       // 事件标志
  uint16_t timeout;          // 定时时间
  uint16_t reloadTimeout;    // 重载时间
  uint8_t active;            // 激活标志
} osalStaticTimer_t;         // 静态定时器结构

// 静态定时器最大数量
#define OSAL_MAX_STATIC_TIMERS  8


extern void osalTimerInit( void );
extern osalTimerRec_t * osal_start_timerEx( uint8_t task_id, uint16_t event_id, uint16_t timeout_value );
extern osalTimerRec_t * osal_start_reload_timer( uint8_t taskID, uint16_t event_id, uint16_t timeout_value );
extern uint8_t osal_stop_timerEx( uint8_t task_id, uint16_t event_id );
extern uint16_t osal_get_timeoutEx( uint8_t task_id, uint16_t event_id );
extern uint8_t osal_timer_num_active( void );
extern uint32_t osal_GetSystemClock( void );
extern void osal_update_timers( void );

// 新增动态定时器相关函数
extern uint16_t osal_get_next_timeout(void);
extern void osal_set_next_timer_interrupt(void);

// 静态定时器相关函数
extern void osal_init_static_timers(void);
extern uint8_t osal_register_static_timer(uint8_t timer_id, uint8_t task_id, uint16_t event_flag, uint16_t timeout_value);
extern uint8_t osal_start_static_timer(uint8_t timer_id);
extern uint8_t osal_stop_static_timer(uint8_t timer_id);
extern uint8_t osal_start_static_reload_timer(uint8_t timer_id, uint16_t timeout_value);

#endif
