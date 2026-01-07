#include "HAL9000.h"
#include "cmd_calculatesum_helper.h"

#include "cal_annotate.h"
#include "cal_seh.h"
#include "print.h"
#include "io.h"
#include "strutils.h"
#include "os_time.h"
#include "thread.h"
#include "ex_timer.h"

#define CALCULATESUM_BUFFER_SIZE    (64 * KB_SIZE)

typedef struct _THREAD_SUM_CONTEXT
{
    QWORD       ByteOffset;         // Starting byte offset for this thread
    QWORD       BytesToProcess;     // Number of bytes for this thread to process
    QWORD       Sum;                // Result: sum of bytes processed by this thread
    PFILE_OBJECT FileHandle;        // File object to read from
    STATUS      Status;             // Status of thread execution
} THREAD_SUM_CONTEXT, *PTHREAD_SUM_CONTEXT;

static
STATUS
(CDECL MS_ABI _CmdCalculateSumThreadFunc)(
    IN      PVOID   Context
    )
{
    PTHREAD_SUM_CONTEXT pContext;
    PBYTE pBuffer;
    QWORD bytesRemaining;
    QWORD bytesRead;
    QWORD currentOffset;
    STATUS status;
    QWORD i;

    UNREFERENCED_PARAMETER(Context);

    pContext = (PTHREAD_SUM_CONTEXT) Context;
    ASSERT(NULL != pContext);

    status = STATUS_SUCCESS;
    pBuffer = NULL;
    bytesRemaining = pContext->BytesToProcess;
    currentOffset = pContext->ByteOffset;
    pContext->Sum = 0;

    __try
    {
        // Allocate a temporary buffer for reading
        pBuffer = ExAllocatePoolWithTag(0, CALCULATESUM_BUFFER_SIZE, HEAP_TEMP_TAG, 0);
        if (NULL == pBuffer)
        {
            LOG_FUNC_ERROR_ALLOC("ExAllocatePoolWithTag", CALCULATESUM_BUFFER_SIZE);
            status = STATUS_HEAP_INSUFFICIENT_RESOURCES;
            __leave;
        }

        // Read file in chunks and calculate sum
        while (0 != bytesRemaining)
        {
            QWORD bytesToRead = (QWORD)min(bytesRemaining, CALCULATESUM_BUFFER_SIZE);

            status = IoReadFile(pContext->FileHandle,
                               bytesToRead,
                               &currentOffset,
                               pBuffer,
                               &bytesRead);
            if (!SUCCEEDED(status))
            {
                LOG_FUNC_ERROR("IoReadFile", status);
                __leave;
            }

            // Sum the bytes read
            for (i = 0; i < bytesRead; ++i)
            {
                pContext->Sum += pBuffer[i];
            }

            bytesRemaining -= bytesRead;
            currentOffset += bytesRead;
        }
    }
    __finally
    {
        if (NULL != pBuffer)
        {
            ExFreePoolWithTag(pBuffer, HEAP_TEMP_TAG);
            pBuffer = NULL;
        }
    }

    pContext->Status = status;
    return status;
}

void
(CDECL CmdCalculateSum)(
    IN      QWORD       NumberOfParameters,
    IN_Z    char*       NumberOfThreadsString,
    IN_Z    char*       FilePath
    )
{
    STATUS status;
    PFILE_OBJECT pFileObject;
    FILE_INFORMATION fileInfo;
    DWORD numThreads;
    PTHREAD *pThreads;
    THREAD_SUM_CONTEXT *pContexts;
    DWORD i;
    QWORD bytesPerThread;
    QWORD remainingBytes;
    QWORD totalSum;

    ASSERT(NumberOfParameters == 2);

    if (NULL == NumberOfThreadsString || NULL == FilePath)
    {
        printf("Usage: /calculatesum $N $FILE\n");
        return;
    }

    // Parse number of threads
    atoi32(&numThreads, NumberOfThreadsString, BASE_TEN);
    if (numThreads == 0)
    {
        printf("Invalid number of threads: %s\n", NumberOfThreadsString);
        return;
    }

    pFileObject = NULL;
    pThreads = NULL;
    pContexts = NULL;
    memzero(&fileInfo, sizeof(FILE_INFORMATION));
    totalSum = 0;

    printf("Will calculate sum of bytes in file: %s using %d threads\n", FilePath, numThreads);

    __try
    {
        // Open the file
        status = IoCreateFile(&pFileObject,
                             FilePath,
                             FALSE,
                             FALSE,
                             FALSE);
        if (!SUCCEEDED(status))
        {
            printf("IoCreateFile failed with status: 0x%x\n", status);
            __leave;
        }

        // Get file information
        status = IoQueryInformationFile(pFileObject, &fileInfo);
        if (!SUCCEEDED(status))
        {
            printf("IoQueryInformationFile failed with status: 0x%x\n", status);
            __leave;
        }

        if (fileInfo.FileSize == 0)
        {
            printf("File is empty. Sum = 0\n");
            __leave;
        }

        printf("File size: %llu bytes\n", fileInfo.FileSize);

        // Allocate thread array
        pThreads = ExAllocatePoolWithTag(PoolAllocateZeroMemory,
                                        sizeof(PTHREAD) * numThreads,
                                        HEAP_TEMP_TAG,
                                        0);
        if (NULL == pThreads)
        {
            LOG_FUNC_ERROR_ALLOC("ExAllocatePoolWithTag", sizeof(PTHREAD) * numThreads);
            status = STATUS_HEAP_INSUFFICIENT_RESOURCES;
            __leave;
        }

        // Allocate context array
        pContexts = ExAllocatePoolWithTag(PoolAllocateZeroMemory,
                                         sizeof(THREAD_SUM_CONTEXT) * numThreads,
                                         HEAP_TEMP_TAG,
                                         0);
        if (NULL == pContexts)
        {
            LOG_FUNC_ERROR_ALLOC("ExAllocatePoolWithTag", sizeof(THREAD_SUM_CONTEXT) * numThreads);
            status = STATUS_HEAP_INSUFFICIENT_RESOURCES;
            __leave;
        }

        // Calculate how many bytes each thread should process
        bytesPerThread = fileInfo.FileSize / numThreads;
        remainingBytes = fileInfo.FileSize % numThreads;

        // Create threads
        for (i = 0; i < numThreads; ++i)
        {
            char threadName[MAX_PATH];

            pContexts[i].FileHandle = pFileObject;
            pContexts[i].ByteOffset = i * bytesPerThread;
            pContexts[i].BytesToProcess = bytesPerThread;
            
            // Give any remaining bytes to the last thread
            if (i == numThreads - 1)
            {
                pContexts[i].BytesToProcess += remainingBytes;
            }

            snprintf(threadName, sizeof(threadName), "CalcSum-%d", i);

            status = ThreadCreate(threadName,
                                 ThreadPriorityDefault,
                                 _CmdCalculateSumThreadFunc,
                                 &pContexts[i],
                                 &pThreads[i]);
            if (!SUCCEEDED(status))
            {
                printf("ThreadCreate failed with status: 0x%x\n", status);
                __leave;
            }
        }

        // Wait for all threads to complete
        for (i = 0; i < numThreads; ++i)
        {
            ThreadWaitForTermination(pThreads[i], &status);
            if (!SUCCEEDED(status))
            {
                printf("ThreadWaitForTermination failed with status: 0x%x\n", status);
                __leave;
            }

            // Check if thread encountered an error
            if (!SUCCEEDED(pContexts[i].Status))
            {
                printf("Thread %d failed with status: 0x%x\n", i, pContexts[i].Status);
                __leave;
            }

            // Add this thread's sum to the total
            totalSum += pContexts[i].Sum;

            printf("Thread %d: processed %llu bytes, sum = %llu\n", 
                   i, pContexts[i].BytesToProcess, pContexts[i].Sum);

            ThreadCloseHandle(pThreads[i]);
            pThreads[i] = NULL;
        }

        printf("\n=== RESULTS ===\n");
        printf("Total sum: %llu\n", totalSum);
    }
    __finally
    {
        if (NULL != pFileObject)
        {
            status = IoCloseFile(pFileObject);
            if (!SUCCEEDED(status))
            {
                printf("IoCloseFile failed with status: 0x%x\n", status);
            }
            pFileObject = NULL;
        }

        if (NULL != pThreads)
        {
            ExFreePoolWithTag(pThreads, HEAP_TEMP_TAG);
            pThreads = NULL;
        }

        if (NULL != pContexts)
        {
            ExFreePoolWithTag(pContexts, HEAP_TEMP_TAG);
            pContexts = NULL;
        }
    }
}
