/*
 * k_mem.c
 *
 *  Created on: Feb 2, 2025
 *      Author: Elena Saada, Kevin Dau, Amy Mittal, Nehemiah Negussie
 */

#include "k_mem.h"

extern uint32_t  _img_end;
extern uint32_t _estack;
extern uint32_t _Min_Stack_Size;

void* heapStart;
void* heapEnd;

meta_data* head = NULL;
meta_data* freeHead = NULL;
int memInit = 0;
size_t metaDataSize = ((sizeof(meta_data) + 3) / 4) * 4;


/*
 * @brief rounds to the nearest multiple of 4 (ceil)
 *
 *
 * @return nearest multiple of 4 (ceil)
 */
int ceil_to_four(int x) {
	return ((x+3)/4)*4;
}

/*
 * @brief initializes OS memory manager
 *
 *
 * @return RTX_OK on success, RTX_ERR otherwise
 */
int k_mem_init() {
	
	if (memInit || !kernelInit){
		return RTX_ERR;
	}

	heapStart = (void*)&_img_end;
    heapEnd = (void*) &_estack - (void*) &_Min_Stack_Size;
    
	// It is assumed that all block here is free, initialize the meta data for this big block
	// Explicitly place the meta_data struct at heapStart
	meta_data *memoryBlock = (meta_data *)heapStart;

	// Initialize the struct at heapStart
	// memoryBlock->start_address = heapStart;
	memoryBlock->next_block = NULL;
	memoryBlock->prev_block = NULL;
	memoryBlock->next_free_block = NULL;
	memoryBlock->prev_free_block = NULL;
	// memoryBlock->data_size = (uint32_t)&_Min_Stack_Size - metaDataSize;
	memoryBlock->data_size = heapEnd - heapStart - metaDataSize;
	memoryBlock->TID = -1;
	memoryBlock->isFree = 1;
   
	// set both heads to the initial block
	head = memoryBlock;
	freeHead = memoryBlock;

	memInit = 1;
	return RTX_OK;
}

void* k_mem_alloc_internal(size_t size, task_t tid) {
	if (!memInit || size == 0) {
		return NULL;
	}

	// align to the nearest 4 bytes (ceiling)
	int normalized_size =  ceil_to_four(size);
	meta_data* traverse = freeHead;
	int current_tid = tid;
	
	while (traverse != NULL) {
		// CASE 1: traverse node data_size is exactly the size to be allocated
		if (traverse->data_size == normalized_size){
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = traverse->next_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = traverse->prev_free_block;
			}

			if (freeHead == traverse) {
				freeHead = freeHead->next_free_block;
			}
			
			// Update the newly allocated block's metadata
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->TID = current_tid;
			traverse->isFree = 0;

			return (void*) ((char*) traverse + metaDataSize);	
		} 
		// CASE 2: traverse node data_size is larger than size to be allocated but not enough leftover to create a new free node (leftover < metaDataSize)
		else if (traverse->data_size > normalized_size && traverse->data_size <= (normalized_size + metaDataSize)){
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = traverse->next_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = traverse->prev_free_block;
			}
			//int leftover = traverse->data_size - normalized_size;
			//int normalized_leftover = (leftover / 4) * 4;
			
			if (freeHead == traverse) {
				freeHead = freeHead->next_free_block;
			}
			//traverse->data_size = normalized_size + normalized_leftover;
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->TID = current_tid;
			traverse->isFree = 0;

			return (void*) ((char*) traverse + metaDataSize);
		}
		// CASE 3: traverse node data_size is larger than size to be allocated and has enough leftover to create a new node
		else if (traverse->data_size > (normalized_size + metaDataSize)){
			// create new memoryblock with the leftover memory after the newly allocated block
			meta_data *new_free_block = (meta_data*) ((char*)traverse + normalized_size + metaDataSize);
			
			// Update surrounding nodes in freelist to point to the new free node
			if (traverse->next_block != NULL) {
				traverse->next_block->prev_block = new_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = new_free_block;
			}
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = new_free_block;
			}
			// [traverse->prev_free]...[traverse->prev][traverse][newmem][traverse->next]...[traverse->next_free]
			// new_memory_block = (char*)traverse + normalized_size + metaDataSize;

			new_free_block->data_size = traverse->data_size - normalized_size - metaDataSize; // original size -> [[allocated size][metadata][free to allocate size]]
			new_free_block->prev_block = traverse;
			new_free_block->next_block = traverse->next_block;

			new_free_block->next_free_block = traverse->next_free_block;
			new_free_block->prev_free_block = traverse->prev_free_block;

			new_free_block->isFree = 1;
			new_free_block->TID = -1;

			if (freeHead == traverse) {
				freeHead = new_free_block;
			}

			// Update the newly allocated block's metadata to allocate it
			traverse->next_block = new_free_block;
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->data_size = normalized_size;
			traverse->isFree = 0;
			traverse->TID = current_tid;		
			
			return (void*) ((char*) traverse + metaDataSize);
		}
		// CASE 4: traverse
		else{
			traverse = traverse->next_free_block;
		}
	}
	
	return NULL;
}


/*
 * @brief allocates `size` bytes of memory using first fit
 *
 * @param size		bytes of memory requested
 *
 * @return			pointer to allocated memory block if successful, NULL otherwise
 */
void* k_mem_alloc(size_t size) {
	if (!memInit || size == 0) {
		return NULL;
	}

	// align to the nearest 4 bytes (ceiling)
	int normalized_size =  ceil_to_four(size);
	meta_data* traverse = freeHead;
	int current_tid = osGetTID();
	
	while (traverse != NULL) {
		// CASE 1: traverse node data_size is exactly the size to be allocated
		if (traverse->data_size == normalized_size){
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = traverse->next_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = traverse->prev_free_block;
			}

			if (freeHead == traverse) {
				freeHead = freeHead->next_free_block;
			}
			
			// Update the newly allocated block's metadata
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->TID = current_tid;
			traverse->isFree = 0;

			return (void*) ((char*) traverse + metaDataSize);	
		} 
		// CASE 2: traverse node data_size is larger than size to be allocated but not enough leftover to create a new free node (leftover < metaDataSize)
		else if (traverse->data_size > normalized_size && traverse->data_size <= (normalized_size + metaDataSize)){
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = traverse->next_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = traverse->prev_free_block;
			}
			//int leftover = traverse->data_size - normalized_size;
			//int normalized_leftover = (leftover / 4) * 4;
			
			if (freeHead == traverse) {
				freeHead = freeHead->next_free_block;
			}
			//traverse->data_size = normalized_size + normalized_leftover;
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->TID = current_tid;
			traverse->isFree = 0;

			return (void*) ((char*) traverse + metaDataSize);
		}
		// CASE 3: traverse node data_size is larger than size to be allocated and has enough leftover to create a new node
		else if (traverse->data_size > (normalized_size + metaDataSize)){
			// create new memoryblock with the leftover memory after the newly allocated block
			meta_data *new_free_block = (meta_data*) ((char*)traverse + normalized_size + metaDataSize);
			
			// Update surrounding nodes in freelist to point to the new free node
			if (traverse->next_block != NULL) {
				traverse->next_block->prev_block = new_free_block;
			}
			if (traverse->next_free_block != NULL) {
				traverse->next_free_block->prev_free_block = new_free_block;
			}
			if (traverse->prev_free_block != NULL) {
				traverse->prev_free_block->next_free_block = new_free_block;
			}
			// [traverse->prev_free]...[traverse->prev][traverse][newmem][traverse->next]...[traverse->next_free]
			// new_memory_block = (char*)traverse + normalized_size + metaDataSize;

			new_free_block->data_size = traverse->data_size - normalized_size - metaDataSize; // original size -> [[allocated size][metadata][free to allocate size]]
			new_free_block->prev_block = traverse;
			new_free_block->next_block = traverse->next_block;

			new_free_block->next_free_block = traverse->next_free_block;
			new_free_block->prev_free_block = traverse->prev_free_block;

			new_free_block->isFree = 1;
			new_free_block->TID = -1;

			if (freeHead == traverse) {
				freeHead = new_free_block;
			}

			// Update the newly allocated block's metadata to allocate it
			traverse->next_block = new_free_block;
			traverse->next_free_block = NULL;
			traverse->prev_free_block = NULL;
			traverse->data_size = normalized_size;
			traverse->isFree = 0;
			traverse->TID = current_tid;		
			
			return (void*) ((char*) traverse + metaDataSize);
		}
		// CASE 4: traverse
		else{
			traverse = traverse->next_free_block;
		}
	}
	
	return NULL;
}


/*
 * @brief frees the chunk of allocated memory pointed to by `ptr`
 *
 * @param ptr		pointer to the chunk of memory requested to be freed (not metadata)
 *
 * @return			RTX_OK on success, RTX_ERR otherwise
 */
int k_mem_dealloc(void* ptr) {
	// error handling
	if (!memInit) {
		return RTX_ERR;
	}

	if (ptr == NULL) {
		return RTX_OK;
	}
	// removing this temporarily until I can figure out how to get the tid of the task that just exit because like? :)
	//int current_tid = osGetTID();
	meta_data* dealloc_block = (meta_data*)((char*) ptr - metaDataSize);
	meta_data* traverse = freeHead;
		
	// check if ptr is valid and not in middle of memory
	// check if owner task is running
	// check if dealloc block is free
	if (
		ptr < heapStart ||
		ptr > heapEnd ||
		ptr !=  (void *)((char*)dealloc_block + metaDataSize) ||
		//current_tid != dealloc_block->TID ||
		dealloc_block->isFree == 1
	) {
		return RTX_ERR;
	}
	// [left][middle][right]
	meta_data* left = dealloc_block->prev_block;
	meta_data* middle = dealloc_block;
	meta_data* right = dealloc_block->next_block;

	// Deallocate memory 
	// Special case: Only one block of memory is being deallocated
	if ((left == NULL) && (right == NULL)) {
		dealloc_block->next_free_block = NULL;
		dealloc_block->prev_free_block = NULL;
		dealloc_block->isFree = 1;
		dealloc_block->TID = -1;
		freeHead = dealloc_block;
	}
	//[free][free][free]
	// adjacent blocks are both free (update metadata location)
	else if ((left != NULL) 
			&& (right != NULL) 
			&& left->isFree == 1 
			&& right->isFree == 1) 
	{	
		left->data_size = left->data_size + middle->data_size + right->data_size + metaDataSize * 2;
		left->next_block = right->next_block;
		left->next_free_block = right->next_free_block;
		if (left->next_block != NULL) {
			left->next_block->prev_block = left;
		}
		if (left->next_free_block != NULL) {
			left->next_free_block->prev_free_block = left;
		}
		left->TID = -1;
		left->isFree = 1;
		
		if (freeHead > left) {
			freeHead = left;
		}
	} 
	// only next block is free (retain metadata location)
	else if ((right != NULL) && right->isFree == 1) {
		middle->data_size = middle->data_size + right->data_size + metaDataSize;
		middle->next_block = right->next_block;
		middle->next_free_block = right->next_free_block;
		if (middle->next_block != NULL) {
			middle->next_block->prev_block = middle;
		}
		if (middle->next_free_block != NULL) { 
			middle->next_free_block->prev_free_block = middle;
		}
		middle->prev_free_block = right->prev_free_block;
		if (middle->prev_free_block != NULL) {
			middle->prev_free_block->next_free_block = middle;
		}

		middle->isFree = 1;
		middle->TID = -1;
		
		if (freeHead > middle) {
			freeHead = middle;
		}
	} 
	// only previous block is free (update metadata location)
	else if ((left != NULL) && left->isFree == 1) {
		left->data_size = left->data_size + middle->data_size + metaDataSize;
		left->next_block = middle->next_block;
		//left->next_free_block = middle->next_free_block;
		if (middle->next_block != NULL) {
			middle->next_block->prev_block = left;
		}

		if (freeHead > left) {
			freeHead = left;
		}
	} 
	// both adjacent blocks aren't free
	else {
		middle->isFree = 1;
		middle->TID = -1;

		if (middle < freeHead) {
			middle->next_free_block = freeHead;
			middle->prev_free_block = NULL;
			freeHead->prev_free_block = middle;
			freeHead = middle;
		}
		else if (freeHead->next_free_block == NULL) {
			freeHead->next_free_block = middle;
			middle->prev_free_block = freeHead;
			middle->next_free_block = NULL;
		}
		else {
			traverse = freeHead;
			
			while (traverse->next_free_block != NULL) {
				if (traverse->isFree != 1) {
					printf("ERROR IN DEALLOC, NOT FREE IN FREELIST\n");
				}
				if (traverse->next_free_block > dealloc_block) {
					// [traverse]...[dealloc]...[traverse->next]
					meta_data* leftOfDealloc = traverse;
					meta_data* rightOfDealloc = traverse->next_free_block;
					dealloc_block->next_free_block = rightOfDealloc;
					dealloc_block->prev_free_block = leftOfDealloc;
					
					leftOfDealloc->next_free_block = dealloc_block;
					rightOfDealloc->prev_free_block = dealloc_block;
					break;
				}
				else {
					traverse = traverse->next_free_block;
				}
			}
			if (traverse->next_free_block == NULL) {
				traverse->next_free_block = dealloc_block;
				dealloc_block->prev_free_block = traverse;
				dealloc_block->next_free_block = NULL;
			}
		}	
	}

	traverse = freeHead;
	if (traverse == NULL) {
		freeHead = dealloc_block;
		return RTX_OK;
	}
	while (traverse->prev_free_block != NULL) {
		traverse = traverse->prev_free_block;
	}
	freeHead = traverse;

	return RTX_OK;
}

/*
 * @brief 				merges two free nodes and updates all affected pointers
 *
 * @param left			left node
 * @param right			right node
 * @param leftIsFree	true if left node is free, false otherwise
 *
 * @return			
 */
// int merge_nodes(meta_data* left, meta_data* right, char leftIsFree) {
// 	// metadata will be stored in the leftmost node
// 	if (leftIsFree) {
// 		left->next_block = right->next_block;
// 		if (right->next_block != NULL) 
// 			right->next_block->prev_block = left;
// 	} else {
// 		if (right->prev_free_block != NULL)
// 			right->prev_free_block->next_free_block = left;
// 		left->next_free_block = right->next_free_block;
// 		if (left->next_free_block != NULL)
// 			left->next_free_block->prev_free_block = left;
// 		if (right->next_block != NULL)
// 			right->next_block->prev_block = left;
// 		left->prev_free_block = right->prev_free_block;
// 		left->data_size = left->data_size + metaDataSize + right->data_size;
// 		left->next_block = right->next_block;
// 	}

// 	// if (freeHead->start_address > left->start_address) {
// 	// 	left->prev_free_block = NULL;
// 	// 	freeHead = left;
// 	// }
// 	return 0;
// }

/*
 * @brief counts the number of free memory blocks less than `size` bytes
 *
 * @param size		minimum size block to count
 *
 * @return			number of free blocks less than `size` bytes
 */
int k_mem_count_extfrag(size_t size) {

	meta_data* traverse = freeHead;
	int count = 0;

	while (traverse != NULL) {
		if (traverse->data_size < size){
			count++;
		}
		traverse = traverse->next_free_block;
	}
	return count;
}
