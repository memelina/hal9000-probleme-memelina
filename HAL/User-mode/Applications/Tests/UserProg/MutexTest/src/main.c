#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"

STATUS
__main(
    DWORD       argc,
    char**      argv
    )
{
    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    STATUS status;
    UM_HANDLE mutex1 = 0;
    UM_HANDLE mutex2 = 0;
    UM_HANDLE mutex3 = 0;
    int testsPassed = 0;
    int testsFailed = 0;

    LOG("=============================================================\n");
    LOG("             Mutex Synchronization Test Suite               \n");
    LOG("=============================================================\n");

    // Test 1: Basic MutexInit and MutexDestroy
    LOG("\n=== Test 1: Basic MutexInit and MutexDestroy ===\n");
    status = SyscallMutexInit(&mutex1);
    if (!SUCCEEDED(status))
    {
        LOG("FAIL: MutexInit returned status 0x%x\n", status);
        testsFailed++;
    }
    else
    {
        LOG("PASS: Mutex initialized at 0x%llx\n", (QWORD)mutex1);
        status = SyscallMutexDestroy(mutex1);
        if (SUCCEEDED(status))
        {
            LOG("PASS: Mutex destroyed successfully\n");
            testsPassed++;
        }
        else
        {
            LOG("FAIL: MutexDestroy returned status 0x%x\n", status);
            testsFailed++;
        }
    }

    // Test 2: Single Acquire and Release
    LOG("\n=== Test 2: Single Acquire and Release ===\n");
    status = SyscallMutexInit(&mutex1);
    if (!SUCCEEDED(status))
    {
        LOG("FAIL: MutexInit returned status 0x%x\n", status);
        testsFailed++;
    }
    else
    {
        status = SyscallMutexAcquire(mutex1);
        if (!SUCCEEDED(status))
        {
            LOG("FAIL: MutexAcquire returned status 0x%x\n", status);
            testsFailed++;
            SyscallMutexDestroy(mutex1);
        }
        else
        {
            LOG("PASS: Mutex acquired\n");
            status = SyscallMutexRelease(mutex1);
            if (!SUCCEEDED(status))
            {
                LOG("FAIL: MutexRelease returned status 0x%x\n", status);
                testsFailed++;
            }
            else
            {
                LOG("PASS: Mutex released\n");
                testsPassed++;
            }
            SyscallMutexDestroy(mutex1);
        }
    }

    // Test 3: Multiple Acquire/Release Cycles
    LOG("\n=== Test 3: Multiple Acquire/Release Cycles ===\n");
    status = SyscallMutexInit(&mutex1);
    if (!SUCCEEDED(status))
    {
        LOG("FAIL: MutexInit returned status 0x%x\n", status);
        testsFailed++;
    }
    else
    {
        int cyclesFailed = 0;
        int i;
        for (i = 0; i < 5; i++)
        {
            status = SyscallMutexAcquire(mutex1);
            if (!SUCCEEDED(status))
            {
                LOG("FAIL: Cycle %d acquire failed\n", i);
                cyclesFailed++;
                break;
            }

            status = SyscallMutexRelease(mutex1);
            if (!SUCCEEDED(status))
            {
                LOG("FAIL: Cycle %d release failed\n", i);
                cyclesFailed++;
                break;
            }
        }

        if (cyclesFailed == 0)
        {
            LOG("PASS: 5 acquire/release cycles completed\n");
            testsPassed++;
        }
        else
        {
            testsFailed++;
        }

        SyscallMutexDestroy(mutex1);
    }

    // Test 4: Multiple Independent Mutexes
    LOG("\n=== Test 4: Multiple Independent Mutexes ===\n");
    status = SyscallMutexInit(&mutex1);
    status |= SyscallMutexInit(&mutex2);
    status |= SyscallMutexInit(&mutex3);

    if (!SUCCEEDED(status))
    {
        LOG("FAIL: Could not initialize three mutexes\n");
        testsFailed++;
        if (mutex1 != 0) SyscallMutexDestroy(mutex1);
        if (mutex2 != 0) SyscallMutexDestroy(mutex2);
        if (mutex3 != 0) SyscallMutexDestroy(mutex3);
    }
    else
    {
        if (mutex1 != mutex2 && mutex2 != mutex3 && mutex1 != mutex3)
        {
            LOG("PASS: All three mutexes have unique handles\n");

            status = SyscallMutexAcquire(mutex1);
            status |= SyscallMutexAcquire(mutex2);
            status |= SyscallMutexAcquire(mutex3);

            if (SUCCEEDED(status))
            {
                LOG("PASS: All three mutexes acquired\n");

                status = SyscallMutexRelease(mutex1);
                status |= SyscallMutexRelease(mutex2);
                status |= SyscallMutexRelease(mutex3);

                if (SUCCEEDED(status))
                {
                    LOG("PASS: All three mutexes released\n");
                    testsPassed++;
                }
                else
                {
                    LOG("FAIL: Release failed\n");
                    testsFailed++;
                }
            }
            else
            {
                LOG("FAIL: Acquire failed\n");
                testsFailed++;
            }
        }
        else
        {
            LOG("FAIL: Mutexes have duplicate handles\n");
            testsFailed++;
        }

        SyscallMutexDestroy(mutex1);
        SyscallMutexDestroy(mutex2);
        SyscallMutexDestroy(mutex3);
    }

    // Test 5: Recursive Acquire
    LOG("\n=== Test 5: Recursive Acquire ===\n");
    status = SyscallMutexInit(&mutex1);
    if (SUCCEEDED(status))
    {
        status = SyscallMutexAcquire(mutex1);
        if (SUCCEEDED(status))
        {
            status = SyscallMutexAcquire(mutex1);
            if (SUCCEEDED(status))
            {
                LOG("PASS: Recursive acquire succeeded\n");
                SyscallMutexRelease(mutex1);
                SyscallMutexRelease(mutex1);
                testsPassed++;
            }
            else
            {
                LOG("INFO: Non-recursive mutex (expected)\n");
                SyscallMutexRelease(mutex1);
                testsPassed++;
            }
        }
        SyscallMutexDestroy(mutex1);
    }
    else
    {
        LOG("FAIL: MutexInit failed\n");
        testsFailed++;
    }

    // Test 6: Invalid Handle
    LOG("\n=== Test 6: Invalid Mutex Handle ===\n");
    status = SyscallMutexAcquire((UM_HANDLE)0xDEADBEEF);
    if (!SUCCEEDED(status))
    {
        LOG("PASS: Invalid acquire rejected\n");
        status = SyscallMutexRelease((UM_HANDLE)0xDEADBEEF);
        if (!SUCCEEDED(status))
        {
            LOG("PASS: Invalid release rejected\n");
            testsPassed++;
        }
        else
        {
            LOG("FAIL: Invalid release accepted\n");
            testsFailed++;
        }
    }
    else
    {
        LOG("FAIL: Invalid acquire accepted\n");
        testsFailed++;
    }

    // Test 7: NULL Pointer
    LOG("\n=== Test 7: NULL Pointer Test ===\n");
    UM_HANDLE* nullPtr = (UM_HANDLE*)0;
    status = SyscallMutexInit(nullPtr);
    if (!SUCCEEDED(status))
    {
        LOG("PASS: NULL pointer rejected for MutexInit\n");
        testsPassed++;
    }
    else
    {
        LOG("FAIL: NULL pointer accepted\n");
        testsFailed++;
    }

    // Print summary
    LOG("\n=============================================================\n");
    LOG("                      Test Summary                          \n");
    LOG("=============================================================\n");
    LOG("Tests Passed: %d\n", testsPassed);
    LOG("Tests Failed: %d\n", testsFailed);
    LOG("Total Tests:  %d\n", testsPassed + testsFailed);

    if (testsFailed == 0)
    {
        LOG("\nAll tests PASSED!\n");
        return STATUS_SUCCESS;
    }
    else
    {
        LOG("\nSome tests FAILED!\n");
        return STATUS_UNSUCCESSFUL;
    }
}
