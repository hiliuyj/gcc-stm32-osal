#ifndef TYPE_H
#define TYPE_H

//此处添加实际使用芯片的对应头文件
#include "stm32f10x.h"
#include <stdint.h>  // 添加标准C99头文件

#define ZSUCCESS                  1
#define INVALID_TASK              2
#define INVALID_MSG_POINTER       3
#define INVALID_EVENT_ID          4
#define INVALID_TIMER_ID          5
#define NO_TIMER_AVAIL            6
#define TASK_NO_TASK              7
#define MSG_BUFFER_NOT_AVAIL      8

typedef unsigned char       BOOL;

//芯片硬件字长
typedef unsigned int        halDataAlign_t;

// 移除了byte类型定义，统一使用标准uint8_t类型

// 移除了以下自定义数据类型定义，使用标准C99类型：
// typedef unsigned char       uint8;    // 改为 uint8_t
// typedef unsigned short      uint16;   // 改为 uint16_t
// typedef unsigned int        uint32;   // 改为 uint32_t
// typedef unsigned short      int16U;   // 改为 uint16_t
// typedef unsigned int        int32U;   // 改为 uint32_t
// typedef signed char         int8;     // 改为 int8_t
// typedef signed short        int16;    // 改为 int16_t
// typedef signed int          int32;    // 改为 int32_t

#ifndef FALSE
  #define FALSE       0
#endif

#ifndef ARRAY_NULL
   #define ARRAY_NULL '\0'
#endif

#ifndef TRUE
   #define TRUE       1
#endif

#ifndef OPEN
   #define OPEN       1
#endif

#ifndef CLOSE
   #define CLOSE      0
#endif

#ifndef NULL
   #define NULL       ((void*) 0 )
#endif

#ifndef HIGH
   #define HIGH       1
#endif

#ifndef LOW
   #define LOW        0
#endif

#ifndef SUCCESS
  #define SUCCESS     1
#endif

#ifndef ERROR
  #define ERROR       0
#endif

//#define CLI()         __set_PRIMASK(1)              // Disable Interrupts
//#define SEI()         __set_PRIMASK(0)              // Enable Interrupts
// #define CLI()         ;              // Disable Interrupts
// #define SEI()         ;              // Enable Interrupts
#define CLI()         __disable_irq()      // 关中断
#define SEI()         __enable_irq()       // 开中断

#define HAL_ENABLE_INTERRUPTS()         SEI()       // Enable Interrupts
#define HAL_DISABLE_INTERRUPTS()        CLI()       // Disable Interrupts
#define HAL_INTERRUPTS_ARE_ENABLED()    SEI()       // Enable Interrupts

extern void  enter_critical(void) ;
extern void exit_critical(void )  ;

#define HAL_ENTER_CRITICAL_SECTION()  enter_critical()
#define HAL_EXIT_CRITICAL_SECTION()  exit_critical()

#endif
