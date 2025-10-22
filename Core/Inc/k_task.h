/*
 * k_task.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */
#pragma once
#include "common.h"
#include "k_mem.h"
#include <limits.h>

#ifndef INC_K_TASK_H_
#define INC_K_TASK_H_

// OS task methods (to be made backward compat)
int osCreateTask(TCB* task);
int osTaskInfo(task_t TID, TCB* task_copy);
int osTaskExit(void);
task_t osGetTID (void);
U32 nextFreeTID();

// Kernel methods
void osKernelInit(void);
int osKernelStart(void);
void osYield(void);

// RT Kernel methods
void osSleep(int timeInMs);
void osPeriodYield();
int osSetDeadline(int deadline, task_t TID);
int osCreateDeadlineTask (int deadline, TCB* task);

void nullTask(void*);
int osCreateNullTask();

#endif /* INC_K_TASK_H_ */
