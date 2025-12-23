#ifndef OSAL_TIMER_H
#define OSAL_TIMER_H

#include "type.h"
#include "timer.h"

// 动态定时器配置常量
// 基于SysTick 24位计数器，72MHz系统时钟计算：最大定时时间约233ms
#define TIMER_MIN_INTERVAL     1   // 最小中断间隔 1ms
#define TIMER_MAX_INTERVAL     233  // 最大中断间隔 233ms

extern void osalTimerInit( void );
extern uint8_t osal_start_timerEx( uint8_t task_id, uint16_t event_id, uint16_t timeout_value );
extern uint8_t osal_start_reload_timer( uint8_t taskID, uint16_t event_id, uint16_t timeout_value );
extern uint8_t osal_stop_timerEx( uint8_t task_id, uint16_t event_id );
extern uint16_t osal_get_timeoutEx( uint8_t task_id, uint16_t event_id );
extern uint8_t osal_timer_num_active( void );
extern uint32_t osal_GetSystemClock( void );
extern void osal_update_timers( void );

// 新增动态定时器相关函数
extern uint16_t osal_get_next_timeout(void);
extern void osal_set_next_timer_interrupt(void);

#endif
