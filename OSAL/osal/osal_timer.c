/**************************************************************************************************
  Filename:       osal_timer.c
  Description:    OSAL Timer definition and manipulation functions.
**************************************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "osal_timer.h"
#include "osal_memory.h"
#include "osal_event.h"
#include "type.h"

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

/*********************************************************************
 * TYPEDEFS
 */

typedef struct
{
  void   *next;
  uint16_t timeout;           //定时时间，每过一个系统时钟会自减
  uint16_t event_flag;        //定时事件，定时时间减完产生任务事件
  uint8_t  task_id;           //响应的任务ID
  uint16_t reloadTimeout;     //重装定时时间
} osalTimerRec_t;           //任务定时器，链表结构

/*********************************************************************
 * GLOBAL VARIABLES
 */

osalTimerRec_t  *timerHead; //任务定时器链表头指针
uint8_t   timerActive;        //标识硬件定时器是否运行

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */
static uint32_t osal_systemClock;   //记录系统时钟
static uint32_t last_configured_interval = 0; //记录上次配置的时间间隔

/*********************************************************************
 * LOCAL FUNCTION PROTOTYPES
 */
osalTimerRec_t *osalAddTimer( uint8_t task_id, uint16_t event_flag, uint16_t timeout );
osalTimerRec_t *osalFindTimer( uint8_t task_id, uint16_t event_flag );
void osalDeleteTimer( osalTimerRec_t *rmTimer );
void osal_timer_activate( uint8_t turn_on );
void osal_timer_hw_setup( uint8_t turn_on );

/*********************************************************************
 * FUNCTIONS
 *********************************************************************/

/*********************************************************************
 * @fn      osalTimerInit
 *
 * @brief   Initialization for the OSAL Timer System.
 *
 * @param   none
 *
 * @return
 */
void osalTimerInit( void )
{
  OSAL_TIMER_TICKINIT();    //初始化硬件定时器
  

  // Initialize the system timer
  osal_timer_activate( FALSE );
  timerActive = FALSE;

  osal_systemClock = 0;
  last_configured_interval = 0;
}

/*********************************************************************
 * @fn      osal_get_next_timeout
 *
 * @brief   Get the next timeout value from all active timers.
 *
 * @param   none
 *
 * @return  next timeout in milliseconds, 0 if no timers
 */
uint16_t osal_get_next_timeout(void)
{
  uint16_t nextTimeout = 0;
  osalTimerRec_t *srchTimer;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  // Head of the timer list
  srchTimer = timerHead;

  // Find the minimum timeout
  while ( srchTimer != NULL )
  {
    if ( srchTimer->timeout > 0 )
    {
      if ( nextTimeout == 0 || srchTimer->timeout < nextTimeout )
      {
        nextTimeout = srchTimer->timeout;
      }
    }
    srchTimer = srchTimer->next;
  }

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return nextTimeout;
}

/*********************************************************************
 * @fn      osal_set_next_timer_interrupt
 *
 * @brief   Set the next timer interrupt based on the next timeout.
 *
 * @param   none
 *
 * @return  none
 */
void osal_set_next_timer_interrupt(void)
{
  uint16_t nextTimeout;

  nextTimeout = osal_get_next_timeout();

  if ( nextTimeout == 0 )
  {
    // No active timers, stop the hardware timer
    if ( timerActive )
    {
      osal_timer_activate( FALSE );
    }
    last_configured_interval = 0;
  }
  else
  {
    // Limit the interval to reasonable bounds
    if ( nextTimeout < TIMER_MIN_INTERVAL )
      nextTimeout = TIMER_MIN_INTERVAL;
    else if ( nextTimeout > TIMER_MAX_INTERVAL )
      nextTimeout = TIMER_MAX_INTERVAL;

    // Set the dynamic timer interval
    OSAL_TIMER_TICKSET( nextTimeout );
    last_configured_interval = nextTimeout;

    // Make sure timer is active
    if ( !timerActive )
    {
      osal_timer_activate( TRUE );
    }
  }
}

/*********************************************************************
 * @fn      osalAdjustTimersAndAdd
 *
 * @brief   Adjust all existing timers and add new timer (synchronization logic).
 *
 * @param   task_id, event_flag, timeout, elapsed_time
 *
 * @return  osalTimerRec_t *
 */
osalTimerRec_t *osalAdjustTimersAndAdd( uint8_t task_id, uint16_t event_flag, uint16_t timeout_value, uint32_t elapsed_time )
{
  osalTimerRec_t *srchTimer;
  
  // 调整所有现有定时器的timeout
  srchTimer = timerHead;
  while ( srchTimer != NULL )
  {
    if ( srchTimer->timeout > elapsed_time )
    {
      srchTimer->timeout = srchTimer->timeout - elapsed_time;
    }
    else
    {
      srchTimer->timeout = 0;
    }
    srchTimer = srchTimer->next;
  }
  
  // 更新系统时钟
  osal_systemClock += elapsed_time;
  
  // 添加新定时器（此时所有定时器都是相对于当前时间的）
  return osalAddTimer( task_id, event_flag, timeout_value );
}

/*********************************************************************
 * @fn      osalAddTimer
 *
 * @brief   Add a timer to the timer list.
 *          Ints must be disabled.
 *
 * @param   task_id
 * @param   event_flag
 * @param   timeout
 *
 * @return  osalTimerRec_t * - pointer to newly created timer
 */
osalTimerRec_t * osalAddTimer( uint8_t task_id, uint16_t event_flag, uint16_t timeout )
{
  osalTimerRec_t *newTimer;
  osalTimerRec_t *srchTimer;

  // Look for an existing timer first
  newTimer = osalFindTimer( task_id, event_flag );
  if ( newTimer )
  {
    // Timer is found - update it.
    newTimer->timeout = timeout;

    return ( newTimer );
  }
  else
  {
    // New Timer
    newTimer = osal_mem_alloc( sizeof( osalTimerRec_t ) );

    if ( newTimer )
    {
      // Fill in new timer
      newTimer->task_id = task_id;
      newTimer->event_flag = event_flag;
      newTimer->timeout = timeout;
      newTimer->next = (void *)NULL;
      newTimer->reloadTimeout = 0;

      // Does the timer list already exist
      if ( timerHead == NULL )
      {
        // Start task list
        timerHead = newTimer;
      }
      else
      {
        // Add it to the end of the timer list
        srchTimer = timerHead;

        // Stop at the last record
        while ( srchTimer->next )
          srchTimer = srchTimer->next;

        // Add to the list
        srchTimer->next = newTimer;
      }
      return ( newTimer );
    }
    else
      return ( (osalTimerRec_t *)NULL );
  }
}

/*********************************************************************
 * @fn      osalFindTimer
 *
 * @brief   Find a timer in a timer list.
 *          Ints must be disabled.
 *
 * @param   task_id
 * @param   event_flag
 *
 * @return  osalTimerRec_t *
 */
osalTimerRec_t *osalFindTimer( uint8_t task_id, uint16_t event_flag )
{
  osalTimerRec_t *srchTimer;

  // Head of the timer list
  srchTimer = timerHead;

  // Stop when found or at the end
  while ( srchTimer )
  {
    if ( srchTimer->event_flag == event_flag &&
         srchTimer->task_id == task_id )
      break;

    // Not this one, check another
    srchTimer = srchTimer->next;
  }

  return ( srchTimer );
}

/*********************************************************************
 * @fn      osalDeleteTimer
 *
 * @brief   Delete a timer from a timer list.
 *
 * @param   table
 * @param   rmTimer
 *
 * @return  none
 */
void osalDeleteTimer( osalTimerRec_t *rmTimer )
{
  // Does the timer list really exist
  if ( rmTimer )
  {
    // Clear the event flag and osalTimerUpdate() will delete 
    // the timer from the list.
    rmTimer->event_flag = 0;
  }
}

/*********************************************************************
 * @fn      osal_timer_activate
 *
 * @brief
 *
 *   Turns the hardware timer on or off
 *
 * @param  uint8_t turn_on - false - turn off, true - turn on
 *
 * @return  none
 */
void osal_timer_activate( uint8_t turn_on )
{
  osal_timer_hw_setup( turn_on );
  timerActive = turn_on;
}

/*********************************************************************
 * @fn      osal_timer_hw_setup
 *
 * @brief
 *
 *   Setup the timer hardware.
 *
 * @param  uint8_t turn_on
 *
 * @return  void
 */
void osal_timer_hw_setup( uint8_t turn_on )
{
  if (turn_on)
  {
    OSAL_TIMER_TICKSTART( ) ;
  }
  else
  {
    OSAL_TIMER_TICKSTOP( );
  }
}
/*********************************************************************
 * @fn      osal_start_timerEx
 *
 * @brief
 *
 *   This function is called to start a timer to expire in n mSecs.
 *   When the timer expires, the calling task will get the specified event.
 *
 * @param   uint8_t taskID - task id to set timer for
 * @param   uint16_t event_id - event to be notified with
 * @param   UNINT16 timeout_value - in milliseconds.
 *
 * @return  SUCCESS, or NO_TIMER_AVAIL.
 */
uint8_t osal_start_timerEx( uint8_t taskID, uint16_t event_id, uint16_t timeout_value )
{
  osalTimerRec_t *newTimer;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  // 统一处理：获取已过时间并同步所有定时器
  uint32_t elapsed_time = OSAL_TIMER_GETELAPSED();
  
  if (elapsed_time > 0)
  {
    // 停止硬件定时器
    OSAL_TIMER_TICKSTOP();
    
    // 调整所有现有定时器并添加新定时器
    newTimer = osalAdjustTimersAndAdd( taskID, event_id, timeout_value, elapsed_time );
  }
  else
  {
    // 没有时间流逝，直接添加定时器
    newTimer = osalAddTimer( taskID, event_id, timeout_value );
  }

  // 重新计算并设置下一个硬件中断间隔
  osal_set_next_timer_interrupt();

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return ( (newTimer != NULL) ? SUCCESS : NO_TIMER_AVAIL );
}

/*********************************************************************
 * @fn      osal_start_reload_timer
 *
 * @brief
 *
 *   This function is called to start a timer to expire in n mSecs.
 *   When the timer expires, the calling task will get the specified event
 *   and the timer will be reloaded with the timeout value.
 *
 * @param   uint8_t taskID - task id to set timer for
 * @param   uint16_t event_id - event to be notified with
 * @param   UNINT16 timeout_value - in milliseconds.
 *
 * @return  SUCCESS, or NO_TIMER_AVAIL.
 */
uint8_t osal_start_reload_timer( uint8_t taskID, uint16_t event_id, uint16_t timeout_value )
{
  osalTimerRec_t *newTimer;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  // 统一处理：获取已过时间并同步所有定时器
  uint32_t elapsed_time = OSAL_TIMER_GETELAPSED();
  
  if (elapsed_time > 0)
  {
    // 停止硬件定时器
    OSAL_TIMER_TICKSTOP();
    
    // 调整所有现有定时器并添加新定时器
    newTimer = osalAdjustTimersAndAdd( taskID, event_id, timeout_value, elapsed_time );
  }
  else
  {
    // 没有时间流逝，直接添加定时器
    newTimer = osalAddTimer( taskID, event_id, timeout_value );
  }
  
  if ( newTimer )
  {
    // Load the reload timeout value
    newTimer->reloadTimeout = timeout_value;
  }

  // 重新计算并设置下一个硬件中断间隔
  osal_set_next_timer_interrupt();

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return ( (newTimer != NULL) ? SUCCESS : NO_TIMER_AVAIL );
}

/*********************************************************************
 * @fn      osal_stop_timerEx
 *
 * @brief
 *
 *   This function is called to stop a timer that has already been started.
 *   If ZSUCCESS, the function will cancel the timer and prevent the event
 *   associated with the timer from being set for the calling task.
 *
 * @param   uint8_t task_id - task id of timer to stop
 * @param   uint16_t event_id - identifier of the timer that is to be stopped
 *
 * @return  SUCCESS or INVALID_EVENT_ID
 */
uint8_t osal_stop_timerEx( uint8_t task_id, uint16_t event_id )
{
  osalTimerRec_t *foundTimer;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  // 直接查找并删除定时器
  foundTimer = osalFindTimer( task_id, event_id );
  if ( foundTimer )
  {
    osalDeleteTimer( foundTimer );
  }

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return ( (foundTimer != NULL) ? SUCCESS : INVALID_EVENT_ID );
}

/*********************************************************************
 * @fn      osal_get_timeoutEx
 *
 * @brief
 *
 * @param   uint8_t task_id - task id of timer to check
 * @param   uint16_t event_id - identifier of timer to be checked
 *
 * @return  Return the timer's tick count if found, zero otherwise.
 */
uint16_t osal_get_timeoutEx( uint8_t task_id, uint16_t event_id )
{
  uint16_t rtrn = 0;
  osalTimerRec_t *tmr;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  tmr = osalFindTimer( task_id, event_id );

  if ( tmr )
  {
    rtrn = tmr->timeout;
  }

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return rtrn;
}

/*********************************************************************
 * @fn      osal_timer_num_active
 *
 * @brief
 *
 *   This function counts the number of active timers.
 *
 * @return  uint8_t - number of timers
 */
uint8_t osal_timer_num_active( void )
{
  uint8_t num_timers = 0;
  osalTimerRec_t *srchTimer;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.

  // Head of the timer list
  srchTimer = timerHead;

  // Count timers in the list
  while ( srchTimer != NULL )
  {
    num_timers++;
    srchTimer = srchTimer->next;
  }

  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  return num_timers;
}

/*********************************************************************
 * @fn      osalTimerUpdate
 *
 * @brief   Update the timer structures for a timer tick.
 *
 * @param   updateTime - actual time passed in milliseconds
 *
 * @return  none
 *********************************************************************/
void osalTimerUpdate( uint16_t updateTime )
{
  osalTimerRec_t *srchTimer;
  osalTimerRec_t *prevTimer;
  uint8_t needReschedule = FALSE;

  HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.
  // Update the system time
  osal_systemClock += updateTime;
  HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.

  // Look for open timer slot
  if ( timerHead != NULL )
  {
    // Add it to the end of the timer list
    srchTimer = timerHead;
    prevTimer = (void *)NULL;

    // Look for open timer slot
    while ( srchTimer )
    {
      osalTimerRec_t *freeTimer = NULL;
     
      HAL_ENTER_CRITICAL_SECTION(); // Hold off interrupts.
      
      if (srchTimer->timeout <= updateTime)
      {
        srchTimer->timeout = 0;
      }
      else
      {
        srchTimer->timeout = srchTimer->timeout - updateTime;
      }
      
      // Check for reloading
      if ( (srchTimer->timeout == 0) && (srchTimer->reloadTimeout) && (srchTimer->event_flag) )
      {
        // Notify the task of a timeout
        osal_set_event( srchTimer->task_id, srchTimer->event_flag );
        
        // Reload the timer timeout value
        srchTimer->timeout = srchTimer->reloadTimeout;
        needReschedule = TRUE;
      }
      
      // When timeout or delete (event_flag == 0)
      if ( srchTimer->timeout == 0 || srchTimer->event_flag == 0 )
      {
        // Take out of list
        if ( prevTimer == NULL )
          timerHead = srchTimer->next;
        else
          prevTimer->next = srchTimer->next;

        // Setup to free memory
        freeTimer = srchTimer;

        // Next
        srchTimer = srchTimer->next;
        needReschedule = TRUE;
      }
      else
      {
        // Get next
        prevTimer = srchTimer;
        srchTimer = srchTimer->next;
      }
      
      HAL_EXIT_CRITICAL_SECTION(); // Re-enable interrupts.
      
      if ( freeTimer )
      {
        if ( freeTimer->timeout == 0 )
        {
          osal_set_event( freeTimer->task_id, freeTimer->event_flag );
        }
        osal_mem_free( freeTimer );
      }
    }

    // Set the next timer interrupt
    if ( needReschedule )
    {
      osal_set_next_timer_interrupt();
    }
  }
  else
  {
    // No timers left, stop the hardware timer
    if ( timerActive )
    {
      osal_timer_activate( FALSE );
    }
  }
}

/*********************************************************************
 * @fn      osal_GetSystemClock()
 *
 * @brief   Read the local system clock.
 *
 * @param   none
 *
 * @return  local clock in milliseconds
 */
uint32_t osal_GetSystemClock( void )
{
  return ( osal_systemClock );
}

/*********************************************************************
 * @fn      osal_update_timers
 *
 * @brief   Update the timer structures for timer ticks.
 *          This function is called from the timer interrupt.
 *
 * @param   none
 *
 * @return  none
 */
//在每次系统定时溢出时调用一次，更新计时器
void osal_update_timers( void )
{
  // 中断发生时，使用上一次配置的时间间隔进行更新
  uint16_t elapsed_time = last_configured_interval;
  
  // 更新定时器
  osalTimerUpdate( elapsed_time );
  
  // 设置下一个硬件中断
  osal_set_next_timer_interrupt();
}
/*********************************************************************
*********************************************************************/
