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
    volatile BYTE* pAllocatedAddress;
    BOOLEAN bPassed;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    pAllocatedAddress = NULL;
    bPassed = FALSE;

    __try
    {
        // Allocate 4 pages of memory
        status = SyscallVirtualAlloc(NULL,
                                     4 * PAGE_SIZE,
                                     VMM_ALLOC_TYPE_RESERVE | VMM_ALLOC_TYPE_COMMIT,
                                     PAGE_RIGHTS_READWRITE,
                                     UM_INVALID_HANDLE_VALUE,
                                     0,
                                     (PVOID*) &pAllocatedAddress);
        if (!SUCCEEDED(status))
        {
            LOG_FUNC_ERROR("SyscallVirtualAlloc", status);
            __leave;
        }

        LOG("Allocated memory at 0x%X\n", pAllocatedAddress);

        // Access and modify the first page to set Accessed and Dirty bits
        pAllocatedAddress[0] = 0xAA;
        LOG("Modified page 0 at offset 0\n");

        // Access and modify the second page
        pAllocatedAddress[PAGE_SIZE] = 0xBB;
        LOG("Modified page 1 at offset PAGE_SIZE\n");

        // Access the third page only (sets Accessed bit, not Dirty)
        volatile BYTE val = pAllocatedAddress[2 * PAGE_SIZE];
        LOG("Accessed page 2 at offset 2*PAGE_SIZE (value: 0x%X)\n", val);

        // Access the fourth page only (sets Accessed bit, not Dirty)
        val = pAllocatedAddress[3 * PAGE_SIZE];
        LOG("Accessed page 3 at offset 3*PAGE_SIZE (value: 0x%X)\n", val);

        LOG("Page status will be logged during scheduler ticks\n");
        bPassed = TRUE;
    }
    __finally
    {
        if (pAllocatedAddress != NULL)
        {
            status = SyscallVirtualFree((PVOID)pAllocatedAddress, 4 * PAGE_SIZE, VMM_FREE_TYPE_RELEASE);
            if (!SUCCEEDED(status))
            {
                LOG_FUNC_ERROR("SyscallVirtualFree", status);
                bPassed = FALSE;
            }
            pAllocatedAddress = NULL;
        }

        if (bPassed)
        {
            LOG_TEST_PASS;
        }
    }

    return STATUS_SUCCESS;
}
