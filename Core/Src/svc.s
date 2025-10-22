/**
  ******************************************************************************
  * @file      svc.s
  * @author    Nehemiah Negussie, Kevin Dau, Elena Saada, Amy Mittal
  * @brief     SVC handler
  ******************************************************************************
  */

  .syntax unified
  .cpu cortex-m4
  .fpu softvfp
  .thumb

  .global SVC_Handler

.thumb_func
SVC_Handler:
  TST lr, #4
  ITE EQ
  MRSEQ r0, MSP
  MRSNE r0, PSP
  B SVC_Handler_Main

  .global PendSV_Handler

.thumb_func
PendSV_Handler:
	MRS r0, PSP
	CMP r0, #0
	BEQ LOAD_CONTEXT
	BNE SAVE_THEN_LOAD_NEXT_CONTEXT

LOAD_CONTEXT:
	BL getPSP
	MRS r0, PSP
	LDMIA r0!, {r4-r11}
	MSR PSP, r0
	MOV LR, #0xFFFFFFFD
	BX LR

SAVE_THEN_LOAD_NEXT_CONTEXT:
	MRS r0, PSP 			// Should hold running thread info
	STMDB r0!, {r4-r11}
	MSR PSP, r0
	BL savePSP
	// Load the next context
	BL getPSP
	MRS r0, PSP
	LDMIA r0!, {r4-r11}
	MSR PSP, r0
	MOV LR, #0xFFFFFFFD
	BX LR



