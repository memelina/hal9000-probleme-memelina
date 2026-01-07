#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"

STATUS
__main(
    DWORD       argc,
    char**      argv
)
{
    STATUS status;
    QWORD value = 0;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    LOG("========================================\n");
    LOG("GLOBAL VARIABLE TEST PROGRAM\n");
    LOG("========================================\n\n");

    // Test 1: Set and retrieve a simple global variable
    LOG("Test 1: Set and retrieve a simple global variable\n");
    status = SyscallSetGlobalVariable("TestVar", sizeof("TestVar"), 0x1234);
    if (SUCCEEDED(status))
    {
        LOG("  SUCCESS: Set TestVar = 0x1234\n");
        
        // Now try to retrieve it
        status = SyscallGetGlobalVariable("TestVar", sizeof("TestVar"), &value);
        if (SUCCEEDED(status) && value == 0x1234)
        {
            LOG("  SUCCESS: Retrieved TestVar = 0x%llX\n", value);
        }
        else
        {
            LOG("  FAILED: Could not retrieve TestVar or value mismatch\n");
        }
    }
    else
    {
        LOG("  FAILED: Could not set TestVar\n");
    }

    // Test 2: Set multiple different variables
    LOG("\nTest 2: Set and retrieve multiple variables\n");
    status = SyscallSetGlobalVariable("var1", sizeof("var1"), 0x1000);
    LOG("  Set var1 = 0x1000, status = 0x%X\n", status);
    
    status = SyscallSetGlobalVariable("var2", sizeof("var2"), 0x2000);
    LOG("  Set var2 = 0x2000, status = 0x%X\n", status);
    
    status = SyscallSetGlobalVariable("var3", sizeof("var3"), 0x3000);
    LOG("  Set var3 = 0x3000, status = 0x%X\n", status);

    // Retrieve them in different order
    status = SyscallGetGlobalVariable("var3", sizeof("var3"), &value);
    if (SUCCEEDED(status) && value == 0x3000)
    {
        LOG("  SUCCESS: var3 = 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: var3 retrieval failed or incorrect value\n");
    }

    status = SyscallGetGlobalVariable("var1", sizeof("var1"), &value);
    if (SUCCEEDED(status) && value == 0x1000)
    {
        LOG("  SUCCESS: var1 = 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: var1 retrieval failed or incorrect value\n");
    }

    // Test 3: Case sensitivity (cool vs Cool)
    LOG("\nTest 3: Case sensitivity test\n");
    status = SyscallSetGlobalVariable("cool", sizeof("cool"), 0x300);
    LOG("  Set 'cool' = 0x300, status = 0x%X\n", status);
    
    // Try to get "Cool" (different case) - should fail
    status = SyscallGetGlobalVariable("Cool", sizeof("Cool"), &value);
    if (status == STATUS_ELEMENT_NOT_FOUND)
    {
        LOG("  SUCCESS: 'Cool' not found (case-sensitive as expected)\n");
    }
    else if (SUCCEEDED(status))
    {
        LOG("  FAILED: 'Cool' should not be found (should be case-sensitive)\n");
    }
    else
    {
        LOG("  ERROR: Unexpected status 0x%X\n", status);
    }

    // Try to get "cool" (correct case) - should succeed
    status = SyscallGetGlobalVariable("cool", sizeof("cool"), &value);
    if (SUCCEEDED(status) && value == 0x300)
    {
        LOG("  SUCCESS: 'cool' found with value 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: Could not retrieve 'cool'\n");
    }

    // Test 4: Non-existent variable
    LOG("\nTest 4: Non-existent variable test\n");
    status = SyscallGetGlobalVariable("NonExistent", sizeof("NonExistent"), &value);
    if (status == STATUS_ELEMENT_NOT_FOUND)
    {
        LOG("  SUCCESS: Non-existent variable correctly returned STATUS_ELEMENT_NOT_FOUND\n");
    }
    else
    {
        LOG("  FAILED: Expected STATUS_ELEMENT_NOT_FOUND, got 0x%X\n", status);
    }

    // Test 5: Update existing variable
    LOG("\nTest 5: Update existing variable\n");
    status = SyscallSetGlobalVariable("UpdateTest", sizeof("UpdateTest"), 0xAAAA);
    LOG("  Initial set: UpdateTest = 0xAAAA, status = 0x%X\n", status);
    
    status = SyscallSetGlobalVariable("UpdateTest", sizeof("UpdateTest"), 0xBBBB);
    LOG("  Updated: UpdateTest = 0xBBBB, status = 0x%X\n", status);
    
    status = SyscallGetGlobalVariable("UpdateTest", sizeof("UpdateTest"), &value);
    if (SUCCEEDED(status) && value == 0xBBBB)
    {
        LOG("  SUCCESS: UpdateTest retrieved with new value 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: UpdateTest update verification failed\n");
    }

    // Test 6: Large QWORD values
    LOG("\nTest 6: Large QWORD values\n");
    status = SyscallSetGlobalVariable("BigValue", sizeof("BigValue"), 0xDEADBEEFCAFEBABE);
    LOG("  Set BigValue = 0xDEADBEEFCAFEBABE, status = 0x%X\n", status);
    
    status = SyscallGetGlobalVariable("BigValue", sizeof("BigValue"), &value);
    if (SUCCEEDED(status) && value == 0xDEADBEEFCAFEBABE)
    {
        LOG("  SUCCESS: BigValue = 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: BigValue test failed\n");
    }

    // Test 7: Verify earlier variables still exist
    LOG("\nTest 7: Verify persistence of multiple variables\n");
    status = SyscallGetGlobalVariable("var2", sizeof("var2"), &value);
    if (SUCCEEDED(status) && value == 0x2000)
    {
        LOG("  SUCCESS: var2 still has value 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: var2 lost or corrupted\n");
    }

    status = SyscallGetGlobalVariable("TestVar", sizeof("TestVar"), &value);
    if (SUCCEEDED(status) && value == 0x1234)
    {
        LOG("  SUCCESS: TestVar still has value 0x%llX\n", value);
    }
    else
    {
        LOG("  FAILED: TestVar lost or corrupted\n");
    }

    LOG("\n========================================\n");
    LOG("Global Variable Test Complete\n");
    LOG("========================================\n\n");

    return STATUS_SUCCESS;
}
