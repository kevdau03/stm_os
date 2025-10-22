/*
 * k_task.c
 *
 *  Created on: Feb 2, 2025
 *      Author: Elena Saada, Kevin Dau, Nehemiah Negussie, Amy Mittal
 */

#include "k_task.h"

TCB TIDMap[MAX_TASKS];
uint32_t* MSP_INIT_VAL;	// Top of the main stack
/* Define kernel-related global variables */

int kernelInit = 0;
int kernelStarted = 0;
int taskExiting = 0;
int taskSleeping = 0;

task_t old_task_tid = 0;
task_t new_task_tid = 0;

// KERNEL FUNCTIONS

/*
 * @brief Initialize all global kernel-level data structures and variables
 */
void osKernelInit(void) {
	// start at 1 but go into 15?
	for (int i = 1; i <= MAX_TIDS; i++){
		// Mark all TIDs as available
		freeTID(i);
		// Init all the tasks to DORMANT
		TIDMap[i].task_stackptr = NULL;
		TIDMap[i].state = DORMANT;
	}
	// only 15 TIDs should be free
	freeTIDs.count = MAX_TIDS;

	// Set the interrupt priorities
	SHPR3 = (SHPR3 & ~(0xFFU << 24)) | (0xF0U << 24);	//SysTick is lowest priority (highest number)
	SHPR3 = (SHPR3 & ~(0xFFU << 16)) | (0xFFU << 16);	//PendSV is in the middle
	SHPR2 = (SHPR2 & ~(0xFFU << 24)) | (0xD0U << 24);	//SVC is highest priority (lowest number)         
	
	// Context switching highest prio
	// Scheduler middle
	// systick lowest
	
	MSP_INIT_VAL = *(uint32_t**)0x0;
	kernelInit = 1;

	int mem_res = k_mem_init();
	// Create the null task so that if there is no task running the null task should be running when we trigger context switch
	int nulltask_res = osCreateNullTask();
	return;
}

/*
 * @brief Run the first task, initialize the scheduling algorithm
 *
 * @return RTX_ERR if the kernel cannot be initialized, no return otherwise
 */
int osKernelStart(void) {
	if(!kernelInit || kernelStarted) {
		return RTX_ERR;
	}

	// TODO: Restart the STM timer
	
	
	// This will aid the context in the assembly code

	__set_PSP(0);

	// there shouldn't be anything running before the kernel start (scheduler will run in svc handler)
	old_task_tid = 0;

	// Set the kernelStarted flag to true
	kernelStarted = 1;

	// NOT RETURNING WTF WHY
	__asm("SVC #1");
}

/*
 * @brief Create a new task, register with the RTX and assign it a task ID
 *
 * @param task 			Pointer to the task TCB to be created
 *
 * @return 				RTX_OK on success, RTX_ERR otherwise
 */
int osCreateTask(TCB* task) {
	// Error handle
	if(freeTIDs.count == 0 || task->stack_size < STACK_SIZE) {
		return RTX_ERR;
	}

	int next_tid = nextFreeTID();
	 
	if (next_tid == 0 ) return RTX_ERR;
	
	U32 next_stack_high = (U32) k_mem_alloc_internal(task->stack_size, next_tid);

	if (next_stack_high == NULL) return RTX_ERR;
	
	// Remove next_tid from list of freeTIDs 
	occupyTID(next_tid);

	task->stack_high = next_stack_high + (U32)task->stack_size;

	task->tid = next_tid;
	task->deadline = 5;
	task->time_remaining = 5;
	task->state = READY;

	// Setting dummy values for thread stack (DO THIS FOR EVERY NEW TASK)
	U32* stackptr = (U32*) task->stack_high;

	*(--stackptr) = 1<<24; //This is xPSR, should be Thumb mode
	*(--stackptr) = (U32)task->ptask; //the function name
	for (int i = 0; i < 14; i++) {
	  *(--stackptr) = 0xA; //An arbitrary number
	}
	// It makes sense there is offset
	task->task_stackptr = stackptr;

	// Populate TIDMap with new task (offset tid by -1 because index start from 0)
	// Disabling IRQ because I don't want systick to do work while I'm changing TIDMap
	__disable_irq();
	TIDMap[next_tid] = *task;
	__enable_irq();
	// TODO: figure out how to track which tasks are sleeping (state?) or ready to implement EDF
	// TODO: make a mechanism to check for the current task 
	// this supervisor call should run the scheduler
	if (kernelStarted) {
		old_task_tid = osGetTID();
		__asm("SVC #1");
	}

	return RTX_OK;
}

void nullTask(void *) {
	// DO NOTHING since it's a null task
	old_task_tid = 0;
	while(1){
	}
}
/*
 * @brief Create the null task
 *
 * @return 				RTX_OK on success, RTX_ERR otherwise
 */
int osCreateNullTask() {
	U32 next_stack_high = (U32) k_mem_alloc_internal(STACK_SIZE, 0);

	if (next_stack_high == NULL) return RTX_ERR;
	
	TCB task;
	task.ptask = &nullTask; 
	task.stack_high = next_stack_high + (U32)task.stack_size;
	task.tid = 0;
	task.state = READY;
	task.stack_size = STACK_SIZE; 				// just minimum size
	task.deadline = INT_MAX; 	// idk how to set this to like forever
	task.time_remaining = task.deadline;

	// Setting dummy values for thread stack (DO THIS FOR EVERY NEW TASK)
	U32* stackptr = (U32*) task.stack_high;

	*(--stackptr) = 1<<24; //This is xPSR, should be Thumb mode
	*(--stackptr) = (U32)task.ptask; //the function name
	for (int i = 0; i < 14; i++) {
	  *(--stackptr) = 0xA; //An arbitrary number
	}
	// It makes sense there is offset
	task.task_stackptr = stackptr;

	TIDMap[0] = task;
	//("SVC #1");
	return RTX_OK;
}
/*
 * @brief Copy task info from the TCB with the specified TID to the TCB pointed to by task_copy
 *
 * @param TID 			ID of the task being copied
 * @param task_copy		Pointer to the TCB being copied to
 *
 * @return				RTX_OK if TID exists, RTX_ERR otherwise
 */
int osTaskInfo(task_t TID, TCB* task_copy) {
	__disable_irq();
	if(TIDMap[TID].task_stackptr == NULL || TIDMap[TID].state == DORMANT) {
		return RTX_ERR;
	}
	task_copy->ptask = TIDMap[TID].ptask;
	task_copy->stack_high = TIDMap[TID].stack_high;
	task_copy->stack_size = TIDMap[TID].stack_size;
	task_copy->state = TIDMap[TID].state;
	task_copy->tid = TIDMap[TID].tid;
	task_copy->deadline = TIDMap[TID].deadline;	
	__enable_irq();
	return RTX_OK;
}

/*
 * @brief Yield current task and run the next task from scheduler
 */
void osYield(void){
	// The scheduler is run and the next task is selected
	if (!kernelStarted)
	{
		return;
	}

	int curr_tid = osGetTID();

	__disable_irq();
	// reset the running task 
	// I mean we gotta set this task to ready too right since the scheduler decides who's running (unlike sleep, that is set to SLEEPING)
	//TIDMap[curr_tid].state = READY;
	TIDMap[curr_tid].time_remaining = TIDMap[curr_tid].deadline;
	
	__enable_irq();
	
	// Set the flag to mark task as not exiting (for the system call to save the msp of this task)
	taskExiting = 0;

	// context switch
	old_task_tid = curr_tid;
	if (kernelStarted) {
		__asm("SVC #2");
	}
}


// RT kernel methods
/*
 * @brief Immediately halt the current running task, sleep it, queue it after timeInMs
 */
void osSleep(int timeInMs){
	// find the current running task tid in tid
	int curr_tid = osGetTID();
	__disable_irq();
	TIDMap[curr_tid].state = SLEEPING;
	TIDMap[curr_tid].sleeptime = timeInMs;		
	__enable_irq();
	// Now actually make it sleep (using syscall?)
	//set taskexiting to 0 (for the system call to save the msp of this task)
	taskExiting = 0;

	old_task_tid = curr_tid;
	
	if (kernelStarted) {
		__asm("SVC #1");
	}
}

/*
 * @brief Yield current task and sleep the task for a period of time calculated by the OS
 */
void osPeriodYield(){
	// set sleep time to remaining run time (time to deadline)
	if (!kernelStarted)
	{
		return;
	}

	int curr_tid = osGetTID();

	// Reset the state of the task to be READY
	__disable_irq();
	TIDMap[curr_tid].state = SLEEPING;
	TIDMap[curr_tid].sleeptime = TIDMap[curr_tid].time_remaining;
	__enable_irq();

	// Set the flag to mark task as not exiting (for the system call)
	taskExiting = 0;

	// context switch
	old_task_tid = curr_tid;
	if (kernelStarted) {
		__asm("SVC #1");
	}
}

/*
 * @brief Set the deadline of the struct with TID to deadline
 *
 * @return RTX_OK when the task with the TID exists, its state is READY and deadline is positive, otherwise return RTX_ERR
 */
int osSetDeadline(int newDeadline, task_t TID) {
	// check if current task is trying to set its own deadline
	// run scheduler
	int curr_TID = osGetTID();

	__disable_irq();
	if (TIDMap[TID].state != READY || TID == curr_TID || newDeadline <= 0) {
		__enable_irq();
		return RTX_ERR;
	}
	else
	{
		if (newDeadline != TIDMap[TID].deadline) {
			TIDMap[TID].deadline = newDeadline;
			TIDMap[TID].time_remaining = newDeadline;
			old_task_tid = curr_TID;
			if (kernelStarted) {
				__enable_irq();
				__asm("SVC #2");
			}
		} else {
			__enable_irq();
			return RTX_OK;
		}
		__enable_irq();
		return RTX_OK;
	}
}

/*
 * @brief Create a task with the deadline, do preemption if new task deadline is less than what current running task got, dynamically allocate a stack
 */
int osCreateDeadlineTask (int deadline, TCB* task) {
	// Error handle
	if(freeTIDs.count == 0 || task->stack_size < STACK_SIZE || deadline <= 0) {
		return RTX_ERR;
	}

	int next_tid = nextFreeTID();
	 
	if (next_tid == 0) return RTX_ERR;
	
	U32 next_stack_high = (U32) k_mem_alloc_internal(task->stack_size, next_tid);

	// this should handle if the memory is too large
	if (next_stack_high == NULL) return RTX_ERR;

	// Remove next_tid from list of freeTIDs (moved next_tid to the head of the queue in nextFreePartition)
	occupyTID(next_tid);

	task->stack_high = next_stack_high +  (U32)task->stack_size;

	task->tid = next_tid;
	task->deadline = deadline;
	task->time_remaining = deadline;
	task->state = READY;

	// Setting dummy values for thread stack (DO THIS FOR EVERY NEW TASK)
	U32* stackptr = (U32*) task->stack_high;

	*(--stackptr) = 1<<24; //This is xPSR, should be Thumb mode
	*(--stackptr) = (U32)task->ptask; //the function name
	for (int i = 0; i < 14; i++) {
	  *(--stackptr) = 0xA; //An arbitrary number
	}
	// It makes sense there is offset
	task->task_stackptr = stackptr;

	// Populate TIDMap with new task (offset tid by -1 because index start from 0)
	__disable_irq();
	TIDMap[next_tid] = *task;
	__enable_irq();

	// TODO: figure out how to track which tasks are sleeping (state?) or ready to implement EDF
	// TODO: make a mechanism to check for the current task 
	if (kernelStarted) {
		old_task_tid = osGetTID();
		__asm("SVC #1");
	}
	return RTX_OK;
}

/*
 * @brief End running task and call next scheduled task, free all resources held by task
 *
 * @return 		nothing on success, RTX_ERR otherwise
 */
int osTaskExit(void) {
	int tid_to_exit = osGetTID();
	__disable_irq();
	if (tid_to_exit == 0) {
		__enable_irq();
		return RTX_ERR;
	}

	// Set the task status to dormant AND readd this tid to freeTID
	k_mem_dealloc((void*)(TIDMap[tid_to_exit].stack_high - (U32)TIDMap[tid_to_exit].stack_size));
	TIDMap[tid_to_exit].state = DORMANT;
	// Re-add TID to list of free TIDs
	freeTID(tid_to_exit);

	// Set the flag to mark task as exiting (for the system call)
	taskExiting = 1;

	old_task_tid = tid_to_exit;
	__enable_irq();
	__asm("SVC #1");

	// shouldn't hit this
	return RTX_ERR;
}

// TODO: Modify osGetTID to our needs
/*
 * @brief Get the current running task's TID
 *
 * @return 		the current running task's TID, 0 if kernel has not started
 */
task_t osGetTID (void) {
	__disable_irq();
	if (kernelInit == 0) {
		__enable_irq();
		return 0;
	}else {
		//int currPID = peek(&schedulerQueue);
		for (int i = 1; i <= MAX_TIDS; i++){

			// For this to work the scheudler should set the RUNNING state
			if (TIDMap[i].state == RUNNING) {
				__enable_irq();
				return i;
			}			
		}
	}
	__enable_irq();
	return TID_NULL;
	
}


// HELPER FUNCTIONS

// TODO: change this so that it uses the TCB with state = DORMANT instead of doing the scuffed space stuff (not necessary) (or actually just use this)
/*
 * @brief Find the next available stack_high, used in OSTaskCreate
 *
 * @param required_space
 *
 * @return the TID of the available TCB partition
 *
 */
U32 nextFreeTID() {
	for (int i = 1; i <= MAX_TIDS; i++) {
		int currentTID = i;
		
		// Skip TID if it is in use
		if (freeTIDs.elements[i-1] == 0) {
			continue;
		} else {
			return currentTID;
		}
	}
	return TID_NULL;
}

// TODO: Take care of edge case where you cannot return head/tail (or count of the scheduler is simply zero)

/*
 * @brief set the PSP value to help aid the assembly code context
 */
void getPSP() {
	// Setting PSP of the to be run tasks
	// TODO: FAT ISSUE - this wouldn't work to run null task :( 
	// should be fixed??
	__disable_irq();
	TCB new_task = TIDMap[new_task_tid];
	__set_PSP((U32)new_task.task_stackptr);
	old_task_tid = new_task_tid; // nemo changes
	__enable_irq();
}

/*
 * @brief save the PSP value to help aid the assembly code context
 */
void savePSP() {
	if(taskExiting == 1) {
		return;
	}
	// TODO: HOW DO I FIND WHICH TASKS TO SAVE PSP since we don't use a queue anymore?
	__disable_irq();
	TIDMap[old_task_tid].task_stackptr = (U32*)__get_PSP();
	__enable_irq();
}
