#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"
#include "cal_seh.h"

STATUS
__main(
    DWORD       argc,
    char**      argv
)
{
    STATUS status;
    PBYTE pAddress;
    BOOLEAN bPassed;
    DWORD i;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    pAddress = NULL;
    bPassed = FALSE;

    __try
    {
        // Allocate a single page of memory
        status = SyscallVirtualAlloc(NULL,
                                     PAGE_SIZE,
                                     VMM_ALLOC_TYPE_COMMIT | VMM_ALLOC_TYPE_RESERVE,
                                     PAGE_RIGHTS_READWRITE,
                                     UM_INVALID_HANDLE_VALUE,
                                     0,
                                     (PVOID*)&pAddress);
        if (!SUCCEEDED(status))
        {
            LOG_FUNC_ERROR("SyscallVirtualAlloc", status);
            __leave;
        }

        LOG("Allocated page at 0x%llX\n", (QWORD)pAddress);

        // Fill the page with a known pattern
        memset(pAddress, 0x91, PAGE_SIZE);
        LOG("Filled page with pattern 0x91\n");

        // Verify the pattern was written
        for (i = 0; i < 10; ++i)
        {
            if (pAddress[i] != 0x91)
            {
                LOG_ERROR("Pattern verification failed at offset %u\n", i);
                __leave;
            }
        }
        LOG("Pattern verification successful\n");

        // Swap the page out
        status = SyscallSwapOut(pAddress);
        if (!SUCCEEDED(status))
        {
            LOG_FUNC_ERROR("SyscallSwapOut", status);
            __leave;
        }
        LOG("Successfully swapped out page\n");

        // Try to access the page - this should trigger a page fault and bring it back
        LOG("Accessing swapped page to trigger page fault...\n");
        for (i = 0; i < PAGE_SIZE; ++i)
        {
            if (pAddress[i] != 0x91)
            {
                LOG_ERROR("Value at offset %u is 0x%x (expected 0x91)\n", i, pAddress[i]);
                __leave;
            }

            // Log every 64 bytes to show progress
            if ((i % 64) == 0)
            {
                LOG("Successfully read offset %u: 0x%x\n", i, pAddress[i]);
            }
        }

        LOG("All page contents verified after swap!\n");
        bPassed = TRUE;
    }
    __finally
    {
        if (pAddress != NULL)
        {
            status = SyscallVirtualFree((PVOID)pAddress, 0, VMM_FREE_TYPE_RELEASE);
            if (!SUCCEEDED(status))
            {
                LOG_FUNC_ERROR("SyscallVirtualFree", status);
                bPassed = FALSE;
            }
            pAddress = NULL;
        }

        if (bPassed)
        {
            LOG_TEST_PASS;
        }
    }

    return STATUS_SUCCESS;
}
