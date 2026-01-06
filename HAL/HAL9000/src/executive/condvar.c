#include "HAL9000.h"
#include "condvar.h"
#include "mutex.h"
#include "thread_internal.h"
#include "cal_annotate.h"

_No_competing_thread_
void
CondVariableInit(
    OUT     PCONDITIONAL_VARIABLE   CondVariable
    )
{
    InitializeListHead(&CondVariable->WaiterList);
}

void
CondVariableWait(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    )
{
    PTHREAD pCurrentThread;
    INTR_STATE oldState;

    pCurrentThread = GetCurrentThread();
    ASSERT(NULL != pCurrentThread);

    // Disable interrupts before manipulating thread state
    oldState = CpuIntrDisable();

    // Add current thread to the waiter list
    InsertTailList(&CondVariable->WaiterList, &pCurrentThread->ReadyList);

    // Acquire the thread's block lock
    ThreadTakeBlockLock();

    // Release the external mutex
    MutexRelease(Lock);

    // Block the thread (this releases BlockLock and handles interrupt state)
    ThreadBlock();

    // When we wake up, reacquire the lock
    MutexAcquire(Lock);

    // Restore interrupt state
    CpuIntrSetState(oldState);
}

void
CondVariableSignal(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    )
{
    PTHREAD pThread;

    ASSERT(NULL != CondVariable);
    ASSERT(NULL != Lock);

    // If there are waiters, wake up one
    if (!IsListEmpty(&CondVariable->WaiterList))
    {
        pThread = CONTAINING_RECORD(RemoveHeadList(&CondVariable->WaiterList), THREAD, ReadyList);
        ASSERT(NULL != pThread);

        // Unblock the thread
        ThreadUnblock(pThread);
    }
}

void
CondVariableBroadcast(
    INOUT   PCONDITIONAL_VARIABLE   CondVariable,
    INOUT   struct _MUTEX*          Lock
    )
{
    PTHREAD pThread;
    PLIST_ENTRY pEntry;

    ASSERT(NULL != CondVariable);
    ASSERT(NULL != Lock);

    // Wake up all waiters
    while (!IsListEmpty(&CondVariable->WaiterList))
    {
        pEntry = RemoveHeadList(&CondVariable->WaiterList);
        pThread = CONTAINING_RECORD(pEntry, THREAD, ReadyList);
        ASSERT(NULL != pThread);

        // Unblock the thread
        ThreadUnblock(pThread);
    }
}
