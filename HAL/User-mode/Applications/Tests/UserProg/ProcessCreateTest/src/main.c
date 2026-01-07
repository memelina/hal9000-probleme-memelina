#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"
#include "cal_seh.h"

#define MAX_TESTS       10

typedef struct _TEST_RESULT
{
    const char* TestName;
    BOOLEAN     Passed;
    const char* Description;
} TEST_RESULT, *PTEST_RESULT;

static TEST_RESULT g_TestResults[MAX_TESTS];
static DWORD g_TestCount = 0;

static
void
_ReportTest(
    const char* TestName,
    BOOLEAN     Passed,
    const char* Description
)
{
    if (g_TestCount >= MAX_TESTS) {
        return;
    }

    g_TestResults[g_TestCount].TestName = TestName;
    g_TestResults[g_TestCount].Passed = Passed;
    g_TestResults[g_TestCount].Description = Description;
    g_TestCount++;

    if (Passed) {
        LOG("[PASS] %s: %s\n", TestName, Description);
    } else {
        LOG("[FAIL] %s: %s\n", TestName, Description);
    }
}

static
void
_PrintSummary(
    void
)
{
    DWORD i;
    DWORD passCount = 0;

    LOG("\n========== TEST SUMMARY ==========\n");

    for (i = 0; i < g_TestCount; i++) {
        if (g_TestResults[i].Passed) {
            passCount++;
        }
    }

    LOG("Total: %u/%u tests passed\n", passCount, g_TestCount);

    if (passCount == g_TestCount) {
        LOG("All tests PASSED!\n");
    } else {
        LOG("Some tests FAILED!\n");
    }

    LOG("==================================\n\n");
}

static
void
_TestProcessCreateNormal(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess;
    PID pidChild;

    LOG("Test: ProcessCreate with Dummy.exe\n");

    // Test creating a simple process
    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        &hProcess
    );

    BOOLEAN passed = SUCCEEDED(status) && hProcess != UM_INVALID_HANDLE_VALUE;
    _ReportTest("ProcessCreateNormal", passed, "Create child process");

    if (passed) {
        LOG("  - Child process handle (PID): 0x%llx\n", hProcess);

        // Try to get the PID of the child process
        status = SyscallProcessGetPid((UM_HANDLE)hProcess, &pidChild);
        if (SUCCEEDED(status)) {
            LOG("  - Child process PID verified: 0x%llx\n", pidChild);
        }
    }
}

static
void
_TestProcessCreateWithArguments(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess;
    const char* pArguments = "arg1 arg2 arg3";

    LOG("Test: ProcessCreate with arguments\n");

    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        (char*)pArguments,
        strlen(pArguments) + 1,
        &hProcess
    );

    BOOLEAN passed = SUCCEEDED(status) && hProcess != UM_INVALID_HANDLE_VALUE;
    _ReportTest("ProcessCreateWithArguments", passed, "Create process with arguments");

    if (passed) {
        LOG("  - Child process with arguments created: PID 0x%llx\n", hProcess);
    }
}

static
void
_TestProcessCreateMultiple(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess1, hProcess2, hProcess3;

    LOG("Test: ProcessCreate multiple children\n");

    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        &hProcess1
    );
    BOOLEAN success1 = SUCCEEDED(status) && hProcess1 != UM_INVALID_HANDLE_VALUE;

    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        &hProcess2
    );
    BOOLEAN success2 = SUCCEEDED(status) && hProcess2 != UM_INVALID_HANDLE_VALUE;

    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        &hProcess3
    );
    BOOLEAN success3 = SUCCEEDED(status) && hProcess3 != UM_INVALID_HANDLE_VALUE;

    BOOLEAN passed = success1 && success2 && success3;
    _ReportTest("ProcessCreateMultiple", passed, "Create multiple child processes");

    if (passed) {
        LOG("  - Created 3 children: 0x%llx, 0x%llx, 0x%llx\n", hProcess1, hProcess2, hProcess3);
    }
}

static
void
_TestProcessCreateInvalidPath(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess;

    LOG("Test: ProcessCreate with invalid path\n");

    status = SyscallProcessCreate(
        "NonExistent.exe",
        sizeof("NonExistent.exe"),
        NULL,
        0,
        &hProcess
    );

    // This should fail because the file doesn't exist
    BOOLEAN passed = !SUCCEEDED(status);
    _ReportTest("ProcessCreateInvalidPath", passed, "Reject non-existent executable");

    if (passed) {
        LOG("  - Correctly rejected invalid path\n");
    } else {
        LOG("  - ERROR: Should have rejected invalid path but got status 0x%x\n", status);
    }
}

static
void
_TestProcessCreateNullPath(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess;

    LOG("Test: ProcessCreate with NULL path\n");

    status = SyscallProcessCreate(
        NULL,
        0,
        NULL,
        0,
        &hProcess
    );

    BOOLEAN passed = !SUCCEEDED(status);
    _ReportTest("ProcessCreateNullPath", passed, "Reject NULL process path");

    if (passed) {
        LOG("  - Correctly rejected NULL path\n");
    }
}

static
void
_TestProcessCreateNullHandle(
    void
)
{
    STATUS status;

    LOG("Test: ProcessCreate with NULL handle pointer\n");

    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        NULL
    );

    BOOLEAN passed = !SUCCEEDED(status);
    _ReportTest("ProcessCreateNullHandle", passed, "Reject NULL handle pointer");

    if (passed) {
        LOG("  - Correctly rejected NULL handle pointer\n");
    }
}

static
void
_TestProcessGetPid(
    void
)
{
    STATUS status;
    UM_HANDLE hProcess;
    PID pidRetrieved;

    LOG("Test: ProcessGetPid for created process\n");

    // First create a process
    status = SyscallProcessCreate(
        "Dummy.exe",
        sizeof("Dummy.exe"),
        NULL,
        0,
        &hProcess
    );

    if (!SUCCEEDED(status)) {
        _ReportTest("ProcessGetPid", FALSE, "Failed to create process for test");
        return;
    }

    // Try to get its PID
    status = SyscallProcessGetPid((UM_HANDLE)hProcess, &pidRetrieved);

    BOOLEAN passed = SUCCEEDED(status) && (pidRetrieved == hProcess);
    _ReportTest("ProcessGetPid", passed, "Retrieve PID from process handle");

    if (passed) {
        LOG("  - PID matches handle: 0x%llx\n", pidRetrieved);
    }
}

int
main(
    int argc,
    char* argv[],
    char* envp[]
)
{
    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);
    UNREFERENCED_PARAMETER(envp);

    LOG("\n========== ProcessCreate Tests ==========\n");
    LOG("Testing process creation and parent-child relationships\n");
    LOG("==========================================\n\n");

    // Run test cases
    _TestProcessCreateNormal();
    _TestProcessCreateWithArguments();
    _TestProcessCreateMultiple();
    _TestProcessCreateInvalidPath();
    _TestProcessCreateNullPath();
    _TestProcessCreateNullHandle();
    _TestProcessGetPid();

    _PrintSummary();

    return 0;
}
