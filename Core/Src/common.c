/*
 * common.c
 *
 *  Created on: Feb 2, 2025
 *      Author: Elena Saada, Kevin Dau, Nehemiah Negussie, Amy Mittal
 */

#include "common.h"

// GLOBAL VARIABLES

freeTIDS freeTIDs;

// HELPER FUNCTIONS

/*
 * @brief Initialize queue with default values
 *
 * @param queue 		Pointer to the queue
 */
void initQueue(Queue* queue) {
	queue->count = 0;
	queue->head = 0;
	queue->tail = 0;
}

/*
 * @brief Add an element to the queue
 *
 * @param queue 		Pointer to the queue
 *
 * @return 				1 if successful, 0 otherwise (queue already full)
 */
int enqueue(Queue* queue, U8 value) {
	if (queue->count >= MAX_TASKS) {
		return 0;
	}
	queue->elements[queue->tail] = value;
	queue->tail = (queue->tail + 1) % MAX_TASKS;
	queue->count++;
	return 1;
}

/*
 * @brief Remove an element from the queue
 *
 * @param queue 		Pointer to the queue
 *
 * @return 				the element popped off of the queue, -1 if the queue is empty
 */
int dequeue(Queue* queue) {
	if (queue->count <= 0) {
		return -1;
	}
	int result = queue->elements[queue->head];
	queue->elements[queue->head] = 0;
	queue->head = (queue->head + 1) % MAX_TASKS;
	queue->count--;
	return result;
}

/*
 * @brief Look at the value at the top of the queue without dequeuing
 *
 * @param queue 		Pointer to the queue
 *
 * @return 				Queue head, -1 if the queue is empty
 */
// int peek(Queue* queue) {
// 	if (queue->count <= 0) {
// 		return -1;
// 	}
// 	return queue->elements[queue->head];
// }

/*
 * @brief Look at the value at the tail of the queue without dequeuing
 *
 * @param queue         Pointer to the queue
 *
 * @return                 Queue tail, -1 if the queue is empty
 */
// int peekTail(Queue* queue) {
//     if (queue->count <= 0) {
//         return -1;
//     }
//     //int tail = (queue->head + queue->count) % MAX_ID;
//     int tail = (queue->tail - 1 + MAX_TASKS) % MAX_TASKS;
//     return queue->elements[tail];
// }

/*
 * @brief set a TID as unavailable (currently in use)
 *
 * @param TID			TID to be removed
 *
 * @return              RTX_ERR if the TID is already occupied
 */
int occupyTID(int TID) {
	if (freeTIDs.elements[TID-1] == 0) {
		return RTX_ERR;
	}
	freeTIDs.elements[TID-1] = 0;
	freeTIDs.count--;
	return RTX_OK;
}

/*
 * @brief 
 *
 * @param TID			TID to be added
 *
 * @return              RTX_ERR if the TID is already free
 */
int freeTID(int TID) {
	if (freeTIDs.elements[TID-1] == 1) {
		return RTX_ERR;
	}
	freeTIDs.elements[TID-1] = 1;
	freeTIDs.count++;
	return RTX_OK;
}
