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
    volatile BYTE* pZeroPage;
    volatile BYTE* pAllocatedAddress;
    BOOLEAN bPassed;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    pZeroPage = (volatile BYTE*) 0;
    pAllocatedAddress = NULL;
    bPassed = FALSE;

    __try
    {
        // Test 1: Try to access page zero without mapping it (should crash)
        LOG("Test 1: Attempting to access page zero without mapping...\n");
        LOG("This should cause a page fault and terminate the process...\n");
        
        // Call the unmapped function before trying to access
        status = SyscallUnmapZeroPage();
        if (!SUCCEEDED(status))
        {
            LOG_FUNC_ERROR("SyscallUnmapZeroPage", status);
            __leave;
        }

        LOG("Page zero marked as unmapped\n");
        
        // Try to access page zero - this should cause termination
        LOG("About to access page zero at 0x%X\n", pZeroPage);
        pZeroPage[0] = 0;  // This should cause a page fault and process termination
        LOG("ERROR: Should not reach here!\n");
        __leave;
    }
    __finally
    {
        if (bPassed)
        {
            LOG_TEST_PASS;
        }
    }

    return STATUS_SUCCESS;
}
