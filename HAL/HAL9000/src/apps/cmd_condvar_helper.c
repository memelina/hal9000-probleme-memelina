#include "HAL9000.h"
#include "cmd_condvar_helper.h"
#include "condvar.h"
#include "mutex.h"
#include "thread.h"
#include "print.h"

// Global test structure for producer-consumer pattern
typedef struct _CONDVAR_TEST_CONTEXT
{
    MUTEX Lock;
    CONDITIONAL_VARIABLE ProducerSignal;
    CONDITIONAL_VARIABLE ConsumerSignal;
    QWORD Buffer;
    BOOLEAN DataAvailable;
    DWORD ProducedCount;
    DWORD ConsumedCount;
} CONDVAR_TEST_CONTEXT, *PCONDVAR_TEST_CONTEXT;

static CONDVAR_TEST_CONTEXT g_TestContext;

static
STATUS
(CDECL MS_ABI _ProducerThread)(
    IN_OPT      PVOID       Context
    )
{
    PCONDVAR_TEST_CONTEXT pCtx = (PCONDVAR_TEST_CONTEXT)Context;
    DWORD itemCount = 5;

    for (DWORD i = 0; i < itemCount; ++i)
    {
        MutexAcquire(&pCtx->Lock);

        // Wait while buffer is full (data available)
        while (pCtx->DataAvailable)
        {
            printf("Producer waiting for buffer space...\n");
            CondVariableWait(&pCtx->ProducerSignal, &pCtx->Lock);
        }

        // Produce item
        pCtx->Buffer = 0x1000 + i;
        pCtx->DataAvailable = TRUE;
        pCtx->ProducedCount++;
        printf("Producer produced item #%d (value: 0x%llX)\n", pCtx->ProducedCount, pCtx->Buffer);

        // Signal consumer
        CondVariableSignal(&pCtx->ConsumerSignal, &pCtx->Lock);

        MutexRelease(&pCtx->Lock);

        // Small delay
        for (volatile int j = 0; j < 1000000; ++j);
    }

    return STATUS_SUCCESS;
}

static
STATUS
(CDECL MS_ABI _ConsumerThread)(
    IN_OPT      PVOID       Context
    )
{
    PCONDVAR_TEST_CONTEXT pCtx = (PCONDVAR_TEST_CONTEXT)Context;
    DWORD itemCount = 5;

    for (DWORD i = 0; i < itemCount; ++i)
    {
        MutexAcquire(&pCtx->Lock);

        // Wait while buffer is empty (no data available)
        while (!pCtx->DataAvailable)
        {
            printf("Consumer waiting for data...\n");
            CondVariableWait(&pCtx->ConsumerSignal, &pCtx->Lock);
        }

        // Consume item
        pCtx->ConsumedCount++;
        printf("Consumer consumed item #%d (value: 0x%llX)\n", pCtx->ConsumedCount, pCtx->Buffer);
        pCtx->DataAvailable = FALSE;

        // Signal producer
        CondVariableSignal(&pCtx->ProducerSignal, &pCtx->Lock);

        MutexRelease(&pCtx->Lock);

        // Small delay
        for (volatile int j = 0; j < 1000000; ++j);
    }

    return STATUS_SUCCESS;
}

void
(CDECL CmdTestCondVar)(
    IN          QWORD       NumberOfParameters
    )
{
    UNREFERENCED_PARAMETER(NumberOfParameters);
    
    // Original implementation - uncommented for Problem 7
    PTHREAD pProducer;
    PTHREAD pConsumer;
    STATUS status;
    STATUS exitStatus;

    ASSERT(NumberOfParameters == 0);

    printf("Starting Conditional Variable Test (Producer-Consumer Pattern)...\n");

    // Initialize test context
    MutexInit(&g_TestContext.Lock, FALSE);
    MutexSetName(&g_TestContext.Lock, "CondVarTestLock");

    CondVariableInit(&g_TestContext.ProducerSignal);
    CondVariableInit(&g_TestContext.ConsumerSignal);
    g_TestContext.Buffer = 0;
    g_TestContext.DataAvailable = FALSE;
    g_TestContext.ProducedCount = 0;
    g_TestContext.ConsumedCount = 0;

    printf("Creating producer thread...\n");
    status = ThreadCreate(
        "CondVarProducer",
        ThreadPriorityDefault,
        _ProducerThread,
        &g_TestContext,
        &pProducer
    );
    if (!SUCCEEDED(status))
    {
        printf("Failed to create producer thread: 0x%x\n", status);
        return;
    }

    printf("Creating consumer thread...\n");
    status = ThreadCreate(
        "CondVarConsumer",
        ThreadPriorityDefault,
        _ConsumerThread,
        &g_TestContext,
        &pConsumer
    );
    if (!SUCCEEDED(status))
    {
        printf("Failed to create consumer thread: 0x%x\n", status);
        return;
    }

    printf("Waiting for producer thread...\n");
    ThreadWaitForTermination(pProducer, &exitStatus);
    printf("Producer thread completed\n");
    ThreadCloseHandle(pProducer);

    printf("Waiting for consumer thread...\n");
    ThreadWaitForTermination(pConsumer, &exitStatus);
    printf("Consumer thread completed\n");
    ThreadCloseHandle(pConsumer);

    printf("\nConditional Variable Test Complete!\n");
    printf("Total Produced: %d\n", g_TestContext.ProducedCount);
    printf("Total Consumed: %d\n", g_TestContext.ConsumedCount);
}
