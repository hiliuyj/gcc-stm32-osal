#ifndef TIMER_H
#define TIMER_H

#include "type.h"

// 动态定时器配置常量
// 基于SysTick 24位计数器，72MHz系统时钟计算：最大定时时间约233ms
#define TIMER_MIN_INTERVAL     1   // 最小中断间隔 1ms
#define TIMER_MAX_INTERVAL     233  // 最大中断间隔 233ms

extern void OSAL_TIMER_TICKINIT(void);
extern void OSAL_TIMER_TICKSTART(void);
extern void OSAL_TIMER_TICKSTOP(void);
extern uint16_t  OSAL_TIMER_TICKSET(uint16_t interval_ms);
extern uint32_t OSAL_TIMER_GETELAPSED(void);

#endif
