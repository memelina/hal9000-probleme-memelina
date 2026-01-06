#include "HAL9000.h"
#include "cmd_mutex_helper.h"
#include "mutex.h"
#include "thread_internal.h"
#include "print.h"

static
STATUS
(CDECL _CmdDisplayMutexPrintFunc)(
    IN      PLIST_ENTRY     ListEntry,
    IN_OPT  PVOID           FunctionContext
    )
{
    PMUTEX pMutex;
    PLIST_ENTRY pWaitEntry;
    PTHREAD pWaitingThread;
    INTR_STATE oldState;

    ASSERT(NULL != ListEntry);
    ASSERT(NULL == FunctionContext);

    pMutex = CONTAINING_RECORD(ListEntry, MUTEX, AllList);

    LockAcquire(&pMutex->MutexLock, &oldState);

    LOG("Mutex [%s]:\n", pMutex->Name);
    LOG("  Holder: ");
    if (pMutex->Holder != NULL) {
        LOG("0x%llX (tid)\n", pMutex->Holder->Id);
    } else {
        LOG("None\n");
    }
    LOG("  Recursivity: %d/%d\n", pMutex->CurrentRecursivityDepth, pMutex->MaxRecursivityDepth);
    LOG("  Waiting threads: ");
    
    if (IsListEmpty(&pMutex->WaitingList)) {
        LOG("None\n");
    } else {
        LOG("\n");
        for (pWaitEntry = pMutex->WaitingList.Flink; 
             pWaitEntry != &pMutex->WaitingList; 
             pWaitEntry = pWaitEntry->Flink) {
            pWaitingThread = CONTAINING_RECORD(pWaitEntry, THREAD, ReadyList);
            LOG("    - 0x%llX\n", pWaitingThread->Id);
        }
    }
    LOG("\n");

    LockRelease(&pMutex->MutexLock, oldState);

    return STATUS_SUCCESS;
}

void
(CDECL CmdDisplayMutex)(
    IN          QWORD       NumberOfParameters
    )
{
    STATUS status;
    PLOCK pMutexListLock;
    PLIST_ENTRY pMutexList;
    INTR_STATE oldState;

    ASSERT(NumberOfParameters == 0);

    MutexSystemGetMutexList(&pMutexListLock, &pMutexList);

    LockAcquire(pMutexListLock, &oldState);

    if (IsListEmpty(pMutexList)) {
        LOG("No mutexes found.\n");
    } else {
        LOG("=== MUTEX INFORMATION ===\n");
        status = ForEachElementExecute(pMutexList, _CmdDisplayMutexPrintFunc, NULL, FALSE);
        ASSERT(SUCCEEDED(status));
    }

    LockRelease(pMutexListLock, oldState);
}
