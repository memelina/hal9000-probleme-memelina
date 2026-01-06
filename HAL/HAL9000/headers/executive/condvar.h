#pragma once

#include "common_lib.h"
#include "list.h"

struct _MUTEX;
struct _THREAD;

typedef struct _CONDITIONAL_VARIABLE
{
    LIST_ENTRY              WaiterList;
} CONDITIONAL_VARIABLE, *PCONDITIONAL_VARIABLE;

//******************************************************************************
// Function:     CondVariableInit
// Description:  Initializes a condition variable.
// Returns:      void
// Parameter:    OUT PCONDITIONAL_VARIABLE CondVariable
//******************************************************************************
_No_competing_thread_
void
CondVariableInit(
    OUT     PCONDITIONAL_VARIABLE   CondVariable
    );

//******************************************************************************
// Function:     CondVariableWait
// Description:  Atomically releases Lock and waits for CondVariable to be 
//               signaled by some other piece of code. After CondVariable is 
//               signaled, Lock is reacquired before returning. The lock must 
//               be held before calling this function.
//               
//               This is a Mesa-style monitor (not Hoare-style). Typically 
//               the caller must recheck the condition after wait completes.
// Returns:      void
// Parameter:    INOUT PCONDITIONAL_VARIABLE CondVariable
// Parameter:    INOUT PMUTEX Lock - must be held before calling
// NOTE:         This function may sleep, so it cannot be called within 
//               an interrupt handler.
//******************************************************************************
void
CondVariableWait(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    );

//******************************************************************************
// Function:     CondVariableSignal
// Description:  If any threads are waiting on CondVariable (protected by 
//               Lock), then this function signals one of them to wake up 
//               from its wait. Lock must be held before calling this function.
// Returns:      void
// Parameter:    INOUT PCONDITIONAL_VARIABLE CondVariable
// Parameter:    INOUT PMUTEX Lock - must be held before calling
// NOTE:         An interrupt handler cannot acquire a lock, so it does not
//               make sense to call this within an interrupt handler.
//******************************************************************************
void
CondVariableSignal(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    );

//******************************************************************************
// Function:     CondVariableBroadcast
// Description:  Wakes up all threads, if any, waiting on CondVariable 
//               (protected by Lock). Lock must be held before calling 
//               this function.
// Returns:      void
// Parameter:    INOUT PCONDITIONAL_VARIABLE CondVariable
// Parameter:    INOUT PMUTEX Lock - must be held before calling
// NOTE:         An interrupt handler cannot acquire a lock, so it does not
//               make sense to call this within an interrupt handler.
//******************************************************************************
void
CondVariableBroadcast(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    );
