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
    PID pid;
    QWORD bytesWritten;
    BYTE testBuffer[16];

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    LOG("========================================\n");
    LOG("DISABLE SYSCALLS TEST PROGRAM\n");
    LOG("========================================\n\n");

    // Test 1: Normal syscall operation
    LOG("Test 1: Normal syscall operation (syscalls enabled)\n");
    status = SyscallProcessGetPid(UM_INVALID_HANDLE_VALUE, &pid);
    if (SUCCEEDED(status))
    {
        LOG("  SUCCESS: SyscallProcessGetPid returned PID=0x%X\n", pid);
    }
    else
    {
        LOG("  FAILED: SyscallProcessGetPid returned status=0x%X\n", status);
    }

    // Test 2: Disable all syscalls
    LOG("\nTest 2: Disabling all syscalls\n");
    status = SyscallDisableSyscalls(TRUE);
    LOG("  SyscallDisableSyscalls(TRUE) returned status=0x%X\n", status);

    // Test 3: Try to use a disabled syscall
    LOG("\nTest 3: Attempting to call syscall while disabled (should fail)\n");
    status = SyscallProcessGetPid(UM_INVALID_HANDLE_VALUE, &pid);
    if (status == STATUS_UNSUPPORTED)
    {
        LOG("  SUCCESS: SyscallProcessGetPid correctly returned STATUS_UNSUPPORTED\n");
    }
    else if (SUCCEEDED(status))
    {
        LOG("  FAILED: SyscallProcessGetPid succeeded when it should have failed\n");
    }
    else
    {
        LOG("  FAILED: SyscallProcessGetPid returned unexpected status=0x%X (expected STATUS_UNSUPPORTED)\n", status);
    }

    // Test 4: SyscallDisableSyscalls itself should still work
    LOG("\nTest 4: SyscallDisableSyscalls itself should work (re-enable)\n");
    status = SyscallDisableSyscalls(FALSE);  // This should work
    LOG("  SyscallDisableSyscalls(FALSE) returned status=0x%X\n", status);

    // Test 5: Re-enable syscalls
    LOG("\nTest 5: Verify syscalls are re-enabled\n");
    if (SUCCEEDED(status))
    {
        // Now try a syscall that was previously disabled
        LOG("  Attempting to call SyscallProcessGetPid (should succeed now)\n");
        status = SyscallProcessGetPid(UM_INVALID_HANDLE_VALUE, &pid);
        if (SUCCEEDED(status))
        {
            LOG("  SUCCESS: SyscallProcessGetPid returned PID=0x%X\n", pid);
        }
        else
        {
            LOG("  FAILED: SyscallProcessGetPid returned status=0x%X\n", status);
        }
    }

    // Test 6: Disable again and try multiple syscalls
    LOG("\nTest 6: Disable syscalls again and verify all are blocked\n");
    status = SyscallDisableSyscalls(TRUE);
    LOG("  SyscallDisableSyscalls(TRUE) returned status=0x%X\n", status);

    LOG("  Attempting SyscallMemset (should fail)\n");
    memset(testBuffer, 0, sizeof(testBuffer));
    status = SyscallMemset((PBYTE)testBuffer, sizeof(testBuffer), 0xFF);
    if (status == STATUS_UNSUPPORTED)
    {
        LOG("    SUCCESS: SyscallMemset correctly returned STATUS_UNSUPPORTED\n");
    }
    else
    {
        LOG("    FAILED: SyscallMemset returned 0x%X (expected STATUS_UNSUPPORTED)\n", status);
    }

    LOG("  Attempting SyscallFileWrite (should fail)\n");
    status = SyscallFileWrite(UM_FILE_HANDLE_STDOUT, (PVOID)"test", 4, &bytesWritten);
    if (status == STATUS_UNSUPPORTED)
    {
        LOG("    SUCCESS: SyscallFileWrite correctly returned STATUS_UNSUPPORTED\n");
    }
    else
    {
        LOG("    FAILED: SyscallFileWrite returned 0x%X (expected STATUS_UNSUPPORTED)\n", status);
    }

    // Test 7: Final re-enable
    LOG("\nTest 7: Final re-enable of syscalls\n");
    status = SyscallDisableSyscalls(FALSE);
    LOG("  SyscallDisableSyscalls(FALSE) returned status=0x%X\n", status);

    if (SUCCEEDED(status))
    {
        status = SyscallProcessGetPid(UM_INVALID_HANDLE_VALUE, &pid);
        if (SUCCEEDED(status))
        {
            LOG("  SUCCESS: Syscalls re-enabled, SyscallProcessGetPid returned PID=0x%X\n", pid);
        }
        else
        {
            LOG("  FAILED: SyscallProcessGetPid returned status=0x%X\n", status);
        }
    }

    LOG("\n========================================\n");
    LOG("DisableSyscalls Test Complete\n");
    LOG("========================================\n\n");

    return STATUS_SUCCESS;
}
