/****************************************************************************************
 * 文件名  ：timer.c
 * 描述    ：硬件定时器配置文件，为osal操作系统提供系统时钟，移植时需要修改的文件
 * 开发平台：
 * 库版本  ：
 ***************************************************************************************/
#include "timer.h"
#include "osal_timer.h"

// 嵌套临界区支持变量
static volatile uint32_t critical_nesting_count = 0;
static  uint32_t saved_primask = 0;

void  enter_critical(void)
{
	// uint32_t _primask = __get_PRIMASK();
    uint32_t _primask;
    __asm volatile ("mrs %0, primask" : "=r" (_primask) : : "memory");

	__disable_irq();
	if (critical_nesting_count == 0)
	{
		saved_primask = _primask;
	}
	critical_nesting_count++;
}

void exit_critical(void )
{
	    if (critical_nesting_count > 0) {
	        critical_nesting_count--;
	        if (critical_nesting_count == 0) {
	            if (!(saved_primask & 0x1)) {
	                __enable_irq();
	            }
	        }
	    }
}

//硬件定时器初始化，设定系统时钟
void OSAL_TIMER_TICKINIT(void)
{
	SysTick_Config(SystemCoreClock / 1000);
}

//开启硬件定时器
void OSAL_TIMER_TICKSTART(void )
{
	// HAL_ResumeTick();
	SysTick->CTRL |=  SysTick_CTRL_ENABLE_Msk;
}

//关闭硬件定时器
void OSAL_TIMER_TICKSTOP(void )
{
	// HAL_SuspendTick();
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}

//动态设置硬件定时器间隔
uint16_t OSAL_TIMER_TICKSET(uint16_t interval_ms)
{
    // 设置新的重装载值
    	uint32_t  s0 = SysTick->CTRL;

    	// 禁用SysTick
        SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;

		// Limit the interval to reasonable bounds
		if (interval_ms < TIMER_MIN_INTERVAL)
			interval_ms = TIMER_MIN_INTERVAL;
		else if (interval_ms > TIMER_MAX_INTERVAL)
			interval_ms = TIMER_MAX_INTERVAL;

        SysTick->LOAD = (uint32_t)((SystemCoreClock / 1000) * interval_ms) - 1;
        SysTick->VAL = 0;
        
        // 重新启用SysTick
        SysTick->CTRL |=  ( SysTick_CTRL_ENABLE_Msk & s0 );

        return  interval_ms;
}

//获取硬件定时器已经过的时间（毫秒）
uint32_t OSAL_TIMER_GETELAPSED(void)
{
    extern uint8_t timerActive;
    
    if (!timerActive) {
        return 0;
    }
    
    uint32_t current_val = SysTick->VAL;
    uint32_t load_val = SysTick->LOAD;
    
    // 计算已经过的时间（毫秒）
    uint32_t elapsed_ticks = load_val - current_val;
    uint32_t elapsed_ms = (elapsed_ticks * 1000) / SystemCoreClock;
    
    return elapsed_ms;
}

//此处添加硬件定时器中断溢出函数，并调用系统时钟更新函数osal_update_timers()
/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
	osal_update_timers();
}
