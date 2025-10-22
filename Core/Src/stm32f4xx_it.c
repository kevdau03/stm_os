/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
#include "common.h"
#include "k_task.h"

/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
	while (1) {}
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
	while (1) {}
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
	while (1) {}
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
	while (1) {}
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
	while (1) {}
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler_Main(unsigned int* svc_args) {
	  unsigned int svc_number;

	  /*
	  * Stack contains:
	  * r0, r1, r2, r3, r12, r14, the return address and xPSR
	  * First argument (r0) is svc_args[0]
	  */
	  svc_number = ( ( char * )svc_args[ 6 ] )[ -2 ] ;

	  task_t current_tid = old_task_tid;
      task_t minimum_deadline_tid = 0;
	  switch( svc_number )
	  {

	    case 0:  /* EnablePrivilegedMode */
			  __set_CONTROL( __get_CONTROL( ) & ~CONTROL_nPRIV_Msk ) ;
			  break;
	    case 1:
        // CASE 1: from kernel start
        // CASE 2: from period yield
        // CASE 3: from sleep
        // CASE 4: from yield

        // Given old_task_tid is keeping track of the current

        // I want this to start from 0 so that I know the null task should be ran or not

        // by nature this assure that the minimum deadline one will have the lowest tid
        for (task_t i=1; i <= MAX_TIDS; i++) {
          if (((TIDMap[i].time_remaining < TIDMap[minimum_deadline_tid].time_remaining) || minimum_deadline_tid == 0) && (TIDMap[i].state == READY || TIDMap[i].state == RUNNING)) {
          minimum_deadline_tid = i;
          }
        }

        // THIS SHOULD SET THE TID of the old min deadline task and the new min deadline task so that
        if (minimum_deadline_tid != current_tid) {
          new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy

          // set which task is supposed to be running to ensure osGetTid() work
          if (old_task_tid == 0) TIDMap[old_task_tid].state = READY;
          TIDMap[new_task_tid].state = RUNNING;
          // trigger context switch
          SCB->ICSR |= 1<<28;
          __asm("isb");
        }
        // shit what if they're both 0??? that means null task must be run after kernel JUST start (since no function yielded yet and all tasks are slept)
        else if (current_tid == 0 && minimum_deadline_tid == 0) {
          //old_task_tid = current_tid; doesn't change so
          new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
          if (old_task_tid == 0) TIDMap[old_task_tid].state = READY;
          TIDMap[new_task_tid].state = RUNNING;
          // trigger context switch
          SCB->ICSR |= 1<<28;
          __asm("isb");
        }
        break;
	    case 2: 

        // by nature this assure that the minimum deadline one will have the lowest tid
        for (task_t i=1; i <= MAX_TIDS; i++) {
          if (((TIDMap[i].time_remaining < TIDMap[minimum_deadline_tid].time_remaining) || minimum_deadline_tid == 0) && (TIDMap[i].state == READY || TIDMap[i].state == RUNNING)) {
          minimum_deadline_tid = i;
          }
        }

        // THIS SHOULD SET THE TID of the old min deadline task and the new min deadline task so that
        if (minimum_deadline_tid != current_tid) {
          new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy

          // set which task is supposed to be running to ensure osGetTid() work
          TIDMap[old_task_tid].state = READY;
          TIDMap[new_task_tid].state = RUNNING;
          // trigger context switch
          SCB->ICSR |= 1<<28;
          __asm("isb");
        }
        // shit what if they're both 0??? that means null task must be run after kernel JUST start (since no function yielded yet and all tasks are slept)
        else if (current_tid == 0 && minimum_deadline_tid == 0) {
          //old_task_tid = current_tid; doesn't change so
          new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
          TIDMap[old_task_tid].state = READY;
          TIDMap[new_task_tid].state = RUNNING;
          // trigger context switch
          SCB->ICSR |= 1<<28;
          __asm("isb");
        }
        break;
      default:    /* unknown SVC */
	    	break;
	  }
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief This function handles Pendable request for system service.
  */
//void PendSV_Handler(void)
//{
//  /* USER CODE BEGIN PendSV_IRQn 0 */
//
//  /* USER CODE END PendSV_IRQn 0 */
//  /* USER CODE BEGIN PendSV_IRQn 1 */
//
//  /* USER CODE END PendSV_IRQn 1 */
//}
  
/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  char context_switch_flag = 0;
	HAL_IncTick();
  if (kernelStarted) {
    for (int i=1; i<MAX_TASKS; i++) {
      if (TIDMap[i].state == RUNNING || TIDMap[i].state == READY){
        TIDMap[i].time_remaining -= 1;
        if (TIDMap[i].time_remaining == 0) {
          TIDMap[i].time_remaining = TIDMap[i].deadline;
          // context switch IMO 
          {
            task_t current_tid = osGetTID();

            // I want this to start from 0 so that I know the null task should be ran or not
            task_t minimum_deadline_tid = 0;
            
            // by nature this assure that the minimum deadline one will have the lowest tid
            for (task_t i=1; i <= MAX_TIDS; i++) {
              // if current tid is lower than the 
              if (((TIDMap[i].time_remaining < TIDMap[minimum_deadline_tid].time_remaining) || minimum_deadline_tid == 0) && (TIDMap[i].state == READY || TIDMap[i].state == RUNNING)) {
                minimum_deadline_tid = i;
              }
            }
            
            // THIS SHOULD SET THE TID of the old min deadline task and the new min deadline task so that
            if (minimum_deadline_tid != current_tid) {
              //old_task_tid = current_tid; doesn't change so 
              new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
    
              // set which task is supposed to be running to ensure osGetTid() work
              //if (old_task_tid == 0)
			  TIDMap[old_task_tid].state = READY;
              TIDMap[new_task_tid].state = RUNNING;
              // trigger context switch
              context_switch_flag = 1;
            }
            else if (current_tid == 0 && minimum_deadline_tid == 0) {
                //old_task_tid = current_tid; doesn't change so 
                new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
                if (old_task_tid == 0) TIDMap[old_task_tid].state = READY;
                TIDMap[new_task_tid].state = RUNNING;
                // trigger context switch
                context_switch_flag = 1;
            }
          }
        }
      }
      else if (TIDMap[i].state == SLEEPING){
        TIDMap[i].sleeptime -= 1;
        if (TIDMap[i].sleeptime == 0) {
          // wake task
          TIDMap[i].state = READY;
          TIDMap[i].time_remaining = TIDMap[i].deadline;

          // context switch? (to run scheduler)
          // running the scheduler and deciding what tasks get to run
          {  
            task_t current_tid = osGetTID();

            // I want this to start from 0 so that I know the null task should be ran or not
            task_t minimum_deadline_tid = 0;
            
            // by nature this assure that the minimum deadline one will have the lowest tid
            for (task_t i=1; i <= MAX_TIDS; i++) {
              // if current tid is lower than the 
              if (((TIDMap[i].time_remaining < TIDMap[minimum_deadline_tid].time_remaining) || minimum_deadline_tid == 0) && (TIDMap[i].state == READY || TIDMap[i].state == RUNNING)) {
                minimum_deadline_tid = i;
              }
            }
            
            
            // THIS SHOULD SET THE TID of the old min deadline task and the new min deadline task so that
            if (minimum_deadline_tid != current_tid) {
              //old_task_tid = current_tid; doesn't change so 
              new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
    
              // set which task is supposed to be running to ensure osGetTid() work
              // if (old_task_tid == 0)
			  TIDMap[old_task_tid].state = READY;
              TIDMap[new_task_tid].state = RUNNING;
              // trigger context switch
              context_switch_flag = 1;
            }

            else if (current_tid == 0 && minimum_deadline_tid == 0) {
                //old_task_tid = current_tid; doesn't change so 
                new_task_tid = minimum_deadline_tid; // should give 0 if we literally cannot find anything to run so that null task runs yayyy
                context_switch_flag = 1;
                TIDMap[old_task_tid].state = READY;
                TIDMap[new_task_tid].state = RUNNING;
                // trigger context switch
            }
          }
        }
      }
    }
  }
  if (context_switch_flag)
  {
    SCB->ICSR |= 1<<28;
    __asm("isb");
  }
}
