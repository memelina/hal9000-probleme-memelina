#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"
#include "cal_seh.h"

// Test for Exercise 8: Random page replacement
// This test allocates multiple pages and triggers page faults
// Each fault should cause a random previously-mapped page to be unmapped
// When that unmapped page is accessed, it should be remapped to the same physical address

#define NUM_PAGES       16

STATUS
__main(
    DWORD       argc,
    char**      argv
)
{
    STATUS status;
    PVOID pages[NUM_PAGES];
    DWORD i, j;
    BYTE value;
    BYTE expected_value;
    BYTE last_byte;
    BYTE expected_last;
    BOOLEAN bPassed;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    LOG("[PageReplacement] Starting page replacement test\n");

    bPassed = FALSE;
    status = STATUS_SUCCESS;
    memzero(pages, sizeof(pages));

    __try
    {
        // Allocate multiple pages
        LOG("[PageReplacement] Allocating %d pages...\n", NUM_PAGES);
        for (i = 0; i < NUM_PAGES; i++)
        {
            // Use SyscallVirtualAlloc to allocate pages
            status = SyscallVirtualAlloc(NULL, 
                                        PAGE_SIZE, 
                                        VMM_ALLOC_TYPE_RESERVE | VMM_ALLOC_TYPE_COMMIT, 
                                        PAGE_RIGHTS_READWRITE,
                                        UM_INVALID_HANDLE_VALUE,
                                        0,
                                        &pages[i]);
            if (!SUCCEEDED(status))
            {
                LOG_FUNC_ERROR("SyscallVirtualAlloc", status);
                __leave;
            }

            // Initialize each page with its index
            memset(pages[i], i & 0xFF, PAGE_SIZE);
            LOG("[PageReplacement] Page %d allocated at 0x%llX\n", i, (QWORD)pages[i]);
        }

        LOG("[PageReplacement] All pages allocated successfully\n");

        // Trigger page faults by accessing each page multiple times
        // This should cause random pages to be unmapped after each fault
        LOG("[PageReplacement] Triggering page faults by accessing all pages...\n");
        for (j = 0; j < 3; j++)
        {
            LOG("[PageReplacement] Pass %d: accessing all pages\n", j + 1);
            for (i = 0; i < NUM_PAGES; i++)
            {
                // Access each page to trigger a fault if it was unmapped
                value = *(BYTE*)pages[i];
                expected_value = (BYTE)(i & 0xFF);

                if (value != expected_value)
                {
                    LOG("[PageReplacement] WARNING: Page %d contains %02X instead of %02X\n",
                           i, value, expected_value);
                }

                // Modify the page to ensure data persistence
                *((BYTE*)pages[i] + PAGE_SIZE - 1) = (BYTE)((j + 1) & 0xFF);
            }
        }

        LOG("[PageReplacement] All pages accessed successfully\n");

        // Verify data integrity
        LOG("[PageReplacement] Verifying data integrity...\n");
        for (i = 0; i < NUM_PAGES; i++)
        {
            // Check first byte (should still be page index)
            value = *(BYTE*)pages[i];
            expected_value = (BYTE)(i & 0xFF);

            // Check last byte (should be from last pass)
            last_byte = *((BYTE*)pages[i] + PAGE_SIZE - 1);
            expected_last = (BYTE)(3 & 0xFF);  // Last pass was j=2 (j+1=3)

            if (value != expected_value)
            {
                LOG("[PageReplacement] ERROR: Page %d first byte mismatch: %02X != %02X\n",
                       i, value, expected_value);
                __leave;
            }

            if (last_byte != expected_last)
            {
                LOG("[PageReplacement] ERROR: Page %d last byte mismatch: %02X != %02X\n",
                       i, last_byte, expected_last);
                __leave;
            }
        }

        LOG("[PageReplacement] Page replacement test completed successfully!\n");
        bPassed = TRUE;
    }
    __finally
    {
        // Free allocated pages
        for (i = 0; i < NUM_PAGES; i++)
        {
            if (pages[i] != NULL)
            {
                status = SyscallVirtualFree(pages[i], PAGE_SIZE, VMM_FREE_TYPE_DECOMMIT | VMM_FREE_TYPE_RELEASE);
                if (!SUCCEEDED(status))
                {
                    LOG_FUNC_ERROR("SyscallVirtualFree", status);
                }
            }
        }
    }

    return bPassed ? STATUS_SUCCESS : STATUS_UNSUCCESSFUL;
}

