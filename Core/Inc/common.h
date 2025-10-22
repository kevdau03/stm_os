/*
 * common.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: If you feel that there are common
 *      C functions corresponding to this
 *      header, then any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#include <stdio.h>
#include "main.h"

#ifndef INC_COMMON_H_
#define INC_COMMON_H_

#define TID_NULL 0 					// predefined Task ID for the NULL task
#define MAX_TASKS 16 				// maximum number of tasks in the system
#define MAX_TIDS MAX_TASKS - 1 		// max value for TID
#define STACK_SIZE 0x200 			// min. size of each task’s stack
#define MAIN_STACK_SIZE 0x400 		// min. size of each task’s stack
#define MAX_STACK 0x4000			// total stack available
#define DORMANT 0					// state of terminated task
#define READY 1 					// state of task that can be scheduled but is not running
#define RUNNING 2 					// state of running task
#define SLEEPING 3					// state of dormant task
#define RTX_OK 1					// kernel operation successful
#define RTX_ERR 0					// kernel operation failure

// interrupts priorities
#define SHPR2 (*((volatile uint32_t*)0xE000ED1C))//SVC is bits 31-28
#define SHPR3 (*((volatile uint32_t*)0xE000ED20))//SysTick is bits 31-28, and PendSV is bits 23-20

typedef unsigned int U32;
typedef unsigned short U16;
typedef char U8;
typedef unsigned int task_t;

/*
 * @brief data structure for task data
 *
 * @param ptask					entry address
 * @param stack_high			starting address of stack (high address)
 * @param tid					task ID
 * @param state					task's state
 * @param stack_size			stack size. Must be a multiple of 8
 * @param deadline				deadline for the task in ms
 * @param time_remaining		time left until we reach deadline in ms;
 * @param sleeptime				time this task need to sleep in ms
 *
 */
typedef struct task_control_block {
	void (*ptask)(void* args);
	U32 stack_high;
	task_t tid;
	U8 state;
	U16 stack_size;
	U32* task_stackptr;
	int deadline;
	int time_remaining;
	int sleeptime;
}TCB;


/*
 * @brief queue data structure (FIFO)
 *
 * @param elements		array of elements
 * @param front			index of the front element of the queue
 * @param tail			index of the last element of the queue
 * @param count			number of elements in the queue
 *
 */
typedef struct {
	U8 elements[MAX_TASKS];
	U8 head;
	U8 tail;
	U8 count;
}Queue;

/*
 * @brief array to keep track of free TIDs
 *
 * @param elements		array of elements
 * @param count			number of elements in the array
 *
 */
typedef struct {
	U8 elements[MAX_TIDS];
	U8 count;
}freeTIDS;

// Queue methods
void initQueue(Queue* queue);
int enqueue(Queue* queue, U8 value);
int dequeue(Queue* queue);
//int peek(Queue* queue);

// freeTIDS array methods
int occupyTID(int TID);
int freeTID(int TID);

extern TCB TIDMap[MAX_TASKS];		// map from TID to TCB pointer
//extern Queue schedulerQueue;	// schedule tasks based on TID
extern freeTIDS freeTIDs;		// array of free TIDs
extern uint32_t* MSP_INIT_VAL;	// Top of the main stack
extern uint32_t* freeptr;		// Next free partition of memory

// Global vars
extern int kernelInit;
extern int kernelStarted;
extern int taskExiting;
extern void* heapStart;
extern void* heapEnd;

extern task_t old_task_tid;
extern task_t new_task_tid;

extern TCB null_task;
#endif /* INC_COMMON_H_ */
