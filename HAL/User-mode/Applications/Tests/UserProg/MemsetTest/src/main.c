#include "common_lib.h"
#include "syscall_if.h"
#include "um_lib_helper.h"
#include "cal_seh.h"

#define TEST_BUFFER_SIZE    1024

typedef struct _TEST_RESULT
{
    const char* TestName;
    BOOLEAN     Passed;
    const char* Description;
} TEST_RESULT, *PTEST_RESULT;

static TEST_RESULT g_TestResults[16];
static DWORD g_TestCount = 0;

// Use static buffers for testing
static BYTE g_TestBuffer[TEST_BUFFER_SIZE];
static BYTE g_TestBuffer2[TEST_BUFFER_SIZE];

static
void
_ReportTest(
    const char* TestName,
    BOOLEAN     Passed,
    const char* Description
)
{
    if (g_TestCount >= 16) {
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
_VerifyMemory(
    PBYTE       Buffer,
    DWORD       BufferSize,
    BYTE        ExpectedValue,
    PBOOLEAN    AllMatch
)
{
    DWORD i;

    *AllMatch = TRUE;
    for (i = 0; i < BufferSize; i++) {
        if (Buffer[i] != ExpectedValue) {
            *AllMatch = FALSE;
            break;
        }
    }
}

STATUS
__main(
    DWORD       argc,
    char**      argv
)
{
    STATUS status;
    DWORD i;
    BOOLEAN allMatch;

    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    LOG("========================================\n");
    LOG("SYSCALL MEMSET TEST PROGRAM\n");
    LOG("========================================\n\n");

    LOG("Using static test buffers at 0x%p and 0x%p\n", g_TestBuffer, g_TestBuffer2);

    // =====================================================
    // TEST 1: Valid memset with full buffer
    // =====================================================
    LOG("\nTEST 1: Valid memset - fill entire buffer\n");
    memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
    
    status = SyscallMemset(g_TestBuffer, TEST_BUFFER_SIZE, 0xAA);
    if (SUCCEEDED(status)) {
        _VerifyMemory(g_TestBuffer, TEST_BUFFER_SIZE, 0xAA, &allMatch);
        _ReportTest("Test1_FullBuffer", allMatch, "Fill entire buffer with 0xAA");
    } else {
        _ReportTest("Test1_FullBuffer", FALSE, "Syscall failed");
    }

    // =====================================================
    // TEST 2: Valid memset with partial buffer
    // =====================================================
    LOG("TEST 2: Valid memset - fill partial buffer\n");
    memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
    
    DWORD partialSize = 256;
    status = SyscallMemset(g_TestBuffer, partialSize, 0x55);
    if (SUCCEEDED(status)) {
        _VerifyMemory(g_TestBuffer, partialSize, 0x55, &allMatch);
        BOOLEAN restCleared = (g_TestBuffer[partialSize] == 0x00);
        _ReportTest("Test2_PartialBuffer", 
                    allMatch && restCleared, 
                    "Fill 256 bytes with 0x55, rest remains 0x00");
    } else {
        _ReportTest("Test2_PartialBuffer", FALSE, "Syscall failed");
    }

    // =====================================================
    // TEST 3: Valid memset with small size (1 byte)
    // =====================================================
    LOG("TEST 3: Valid memset - single byte\n");
    memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
    
    status = SyscallMemset(g_TestBuffer, 1, 0xFF);
    if (SUCCEEDED(status)) {
        BOOLEAN matched = (g_TestBuffer[0] == 0xFF) && (g_TestBuffer[1] == 0x00);
        _ReportTest("Test3_SingleByte", matched, "Fill 1 byte with 0xFF");
    } else {
        _ReportTest("Test3_SingleByte", FALSE, "Syscall failed");
    }

    // =====================================================
    // TEST 4: Invalid memset - NULL pointer
    // =====================================================
    LOG("TEST 4: Invalid memset - NULL pointer\n");
    status = SyscallMemset(NULL, 100, 0xAA);
    if (!SUCCEEDED(status)) {
        _ReportTest("Test4_NullPointer", TRUE, "Correctly rejected NULL pointer");
    } else {
        _ReportTest("Test4_NullPointer", FALSE, "Should have rejected NULL pointer");
    }

    // =====================================================
    // TEST 5: Invalid memset - kernel memory address
    // =====================================================
    LOG("TEST 5: Invalid memset - kernel memory address\n");
    PBYTE kernelAddr = (PBYTE)0xFFFF800000000000;
    status = SyscallMemset(kernelAddr, 100, 0xAA);
    if (!SUCCEEDED(status)) {
        _ReportTest("Test5_KernelMemory", TRUE, "Correctly rejected kernel address");
    } else {
        _ReportTest("Test5_KernelMemory", FALSE, "Should have rejected kernel address");
    }

    // =====================================================
    // TEST 6: Valid memset with zero bytes
    // =====================================================
    LOG("TEST 6: Valid memset - zero bytes to write\n");
    memset(g_TestBuffer, 0x11, TEST_BUFFER_SIZE);
    status = SyscallMemset(g_TestBuffer, 0, 0xAA);
    if (SUCCEEDED(status)) {
        BOOLEAN unchanged = (g_TestBuffer[0] == 0x11) && (g_TestBuffer[1] == 0x11);
        _ReportTest("Test6_ZeroBytes", unchanged, "Writing 0 bytes doesn't change buffer");
    } else {
        _ReportTest("Test6_ZeroBytes", FALSE, "Syscall failed");
    }

    // =====================================================
    // TEST 7: Different values (0x00, 0xFF, etc.)
    // =====================================================
    LOG("TEST 7: Valid memset - different byte values\n");
    DWORD testValues[] = { 0x00, 0x55, 0xAA, 0xFF };
    BOOLEAN allValueTests = TRUE;
    
    for (i = 0; i < 4; i++) {
        memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
        status = SyscallMemset(g_TestBuffer, 128, (BYTE)testValues[i]);
        if (!SUCCEEDED(status)) {
            allValueTests = FALSE;
            break;
        }
        _VerifyMemory(g_TestBuffer, 128, (BYTE)testValues[i], &allMatch);
        if (!allMatch) {
            allValueTests = FALSE;
            break;
        }
    }
    _ReportTest("Test7_DifferentValues", allValueTests, "Fill with 0x00, 0x55, 0xAA, 0xFF");

    // =====================================================
    // TEST 8: Verify boundary conditions
    // =====================================================
    LOG("TEST 8: Valid memset - boundary conditions\n");
    memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
    
    status = SyscallMemset(g_TestBuffer, 512, 0xAA);
    BOOLEAN firstHalf = TRUE;
    BOOLEAN secondHalf = TRUE;
    
    if (SUCCEEDED(status)) {
        _VerifyMemory(g_TestBuffer, 512, 0xAA, &firstHalf);
        _VerifyMemory(&g_TestBuffer[512], TEST_BUFFER_SIZE - 512, 0x00, &secondHalf);
        _ReportTest("Test8_Boundaries", 
                    firstHalf && secondHalf, 
                    "Correct boundary between filled and unfilled regions");
    } else {
        _ReportTest("Test8_Boundaries", FALSE, "Syscall failed");
    }

    // =====================================================
    // TEST 9: Invalid memset - overflow beyond valid region
    // =====================================================
    LOG("TEST 9: Invalid memset - overflow beyond valid region\n");
    status = SyscallMemset(g_TestBuffer, TEST_BUFFER_SIZE + 1024, 0xAA);
    if (!SUCCEEDED(status)) {
        _ReportTest("Test9_BoundaryOverflow", TRUE, "Correctly rejected overflow");
    } else {
        _ReportTest("Test9_BoundaryOverflow", FALSE, "Should have rejected boundary overflow");
    }

    // =====================================================
    // TEST 10: Multiple consecutive memsets
    // =====================================================
    LOG("TEST 10: Valid memset - multiple operations\n");
    memset(g_TestBuffer, 0x00, TEST_BUFFER_SIZE);
    
    BOOLEAN multipleOpsSuccess = TRUE;
    status = SyscallMemset(g_TestBuffer, 256, 0x11);
    if (!SUCCEEDED(status)) multipleOpsSuccess = FALSE;
    
    status = SyscallMemset(&g_TestBuffer[256], 256, 0x22);
    if (!SUCCEEDED(status)) multipleOpsSuccess = FALSE;
    
    status = SyscallMemset(&g_TestBuffer[512], 256, 0x33);
    if (!SUCCEEDED(status)) multipleOpsSuccess = FALSE;
    
    BOOLEAN seg1Ok = TRUE, seg2Ok = TRUE, seg3Ok = TRUE;
    _VerifyMemory(g_TestBuffer, 256, 0x11, &seg1Ok);
    _VerifyMemory(&g_TestBuffer[256], 256, 0x22, &seg2Ok);
    _VerifyMemory(&g_TestBuffer[512], 256, 0x33, &seg3Ok);
    
    _ReportTest("Test10_MultipleOps", 
                multipleOpsSuccess && seg1Ok && seg2Ok && seg3Ok,
                "Three consecutive memsets with different values");

    // =====================================================
    // SUMMARY
    // =====================================================
    LOG("\n========================================\n");
    LOG("TEST SUMMARY\n");
    LOG("========================================\n");

    DWORD passCount = 0;
    for (i = 0; i < g_TestCount; i++) {
        LOG("%s: %s\n", 
            g_TestResults[i].Passed ? "[PASS]" : "[FAIL]",
            g_TestResults[i].TestName);
        if (g_TestResults[i].Passed) {
            passCount++;
        }
    }

    LOG("\nTotal: %u/%u tests passed\n", passCount, g_TestCount);
    LOG("========================================\n\n");

    return STATUS_SUCCESS;
}
