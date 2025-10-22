/*
 * k_mem.h
 *
 *  Created on: Jan 5, 2024
 *      Author: Elena Saada, Kevin Dau, Amy Mittal, Nehemiah Negussie
 *
 *      NOTE: any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */
#pragma once
#include "common.h"
#include "k_task.h"

#ifndef INC_K_MEM_H_
#define INC_K_MEM_H_

int k_mem_init();
void *k_mem_alloc(size_t size);
void *k_mem_alloc_internal(size_t size, task_t tid);
int k_mem_dealloc(void *ptr);
int k_mem_count_extfrag(size_t size);
/* @brief data structure for dynamically allocated data meta data
 *
 * @param       start_address       start address of data (including metadata)
 * @param       data_size           size of data in bytes (not including metadata)
 * @param       prev_block          pointer to the metadata of the previous block
 * @param       next_block          pointer to the metadata of the next block
 * @param       prev_free_block     pointer to the metadata of the previous free block
 * @param       next_free_block     pointer to the metadata of the next free block
 * @param       isFree              keeps track of this chunk's status
 * @param       TID                 task id of the owner, -1 if kernel
 *
 */
typedef struct meta_data
{
    void *start_address;
    size_t data_size;
    struct meta_data *prev_block;
    struct meta_data *next_block;
    struct meta_data *prev_free_block;
    struct meta_data *next_free_block;
    char isFree;
    int TID;
} meta_data;

extern meta_data *head;
extern meta_data *freeHead;
extern size_t metaDataSize;
extern int memInit;

// int merge_nodes(meta_data* left, meta_data* right, char leftIsFree);
int ceil_to_four(int x);
#endif /* INC_K_MEM_H_ */