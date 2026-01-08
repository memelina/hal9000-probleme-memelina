#include "HAL9000.h"
#include "syscall.h"
#include "gdtmu.h"
#include "syscall_defs.h"
#include "syscall_func.h"
#include "syscall_no.h"
#include "thread.h"
#include "thread_internal.h"
#include "mmu.h"
#include "vmm.h"
#include "process_internal.h"
#include "dmp_cpu.h"
#include "thread.h"
#include "iomu.h"
#include "cal_annotate.h"
#include "cal_assembly.h"
#include "cal_seh.h"

extern void MS_ABI SyscallEntry();

#define SYSCALL_IF_VERSION_KM       SYSCALL_IMPLEMENTED_IF_VERSION

// Global variable management structures
#define GLOBAL_VAR_MAX_NAME_LENGTH  256
#define GLOBAL_VAR_MAX_VARIABLES    256

typedef struct _GLOBAL_VARIABLE
{
    char            VarName[GLOBAL_VAR_MAX_NAME_LENGTH];
    QWORD           Value;
    LIST_ENTRY      ListEntry;
} GLOBAL_VARIABLE, *PGLOBAL_VARIABLE;

typedef struct _GLOBAL_VARIABLES_DATA
{
    LOCK            Lock;
    LIST_ENTRY      VariableList;
    DWORD           VariableCount;
} GLOBAL_VARIABLES_DATA, *PGLOBAL_VARIABLES_DATA;

static GLOBAL_VARIABLES_DATA g_GlobalVars = { 0 };

void
_SyscallPreinitGlobalVariables(
    void
    )
{
    LockInit(&g_GlobalVars.Lock);
    LockSetName(&g_GlobalVars.Lock, "GlobalVars");
    InitializeListHead(&g_GlobalVars.VariableList);
    g_GlobalVars.VariableCount = 0;
}

void
MS_ABI
SyscallHandler(
    INOUT   COMPLETE_PROCESSOR_STATE    *CompleteProcessorState
    )
{
    SYSCALL_ID sysCallId;
    PQWORD pSyscallParameters;
    PQWORD pParameters;
    STATUS status;
    REGISTER_AREA* usermodeProcessorState;

    ASSERT(CompleteProcessorState != NULL);

    // It is NOT ok to setup the FMASK so that interrupts will be enabled when the system call occurs
    // The issue is that we'll have a user-mode stack and we wouldn't want to receive an interrupt on
    // that stack. This is why we only enable interrupts here.
    ASSERT(CpuIntrGetState() == INTR_OFF);
    CpuIntrSetState(INTR_ON);

    LOG_TRACE_USERMODE("The syscall handler has been called!\n");

    status = STATUS_SUCCESS;
    pSyscallParameters = NULL;
    pParameters = NULL;
    usermodeProcessorState = &CompleteProcessorState->RegisterArea;

    __try
    {
        if (LogIsComponentTraced(LogComponentUserMode))
        {
            DumpProcessorState(CompleteProcessorState);
        }

        // Check if indeed the shadow stack is valid (the shadow stack is mandatory)
        pParameters = (PQWORD)usermodeProcessorState->RegisterValues[RegisterRbp];
        status = MmuIsBufferValid(pParameters, SHADOW_STACK_SIZE, PAGE_RIGHTS_READ, GetCurrentProcess());
        if (!SUCCEEDED(status))
        {
            LOG_FUNC_ERROR("MmuIsBufferValid", status);
            __leave;
        }

        sysCallId = usermodeProcessorState->RegisterValues[RegisterR8];

        LOG_TRACE_USERMODE("System call ID is %u\n", sysCallId);

        // The first parameter is the system call ID, we don't care about it => +1
        pSyscallParameters = (PQWORD)usermodeProcessorState->RegisterValues[RegisterRbp] + 1;

        // Check if syscalls are disabled for this process (except for SyscallIdDisableSyscalls itself)
        if ((sysCallId != SyscallIdDisableSyscalls) && GetCurrentProcess()->SyscallsDisabled)
        {
            LOG_WARNING("Syscall %u blocked: syscalls are disabled for process %s (PID 0x%X)\n",
                        sysCallId, ProcessGetName(GetCurrentProcess()), GetCurrentProcess()->Id);
            status = STATUS_UNSUPPORTED;
            __leave;
        }

        // Dispatch syscalls
        switch (sysCallId)
        {
        case SyscallIdIdentifyVersion:
            status = SyscallValidateInterface((SYSCALL_IF_VERSION)*pSyscallParameters);
            break;
          case SyscallIdProcessExit:
            status = SyscallProcessExit((STATUS)*pSyscallParameters);
            break;
        case SyscallIdThreadExit:
            status = SyscallThreadExit((STATUS)*pSyscallParameters);
            break;
        case SyscallIdFileWrite:
            status = SyscallFileWrite(
                (UM_HANDLE)pSyscallParameters[0],
                (PVOID)pSyscallParameters[1],
                (QWORD)pSyscallParameters[2],
                (QWORD*)pSyscallParameters[3]
            );
            break;
        case SyscallIdMemset:
            status = SyscallMemset(
                (PBYTE)pSyscallParameters[0],
                (DWORD)pSyscallParameters[1],
                (BYTE)pSyscallParameters[2]
            );
            break;
        case SyscallIdProcessCreate:
            status = SyscallProcessCreate(
                (char*)pSyscallParameters[0],
                (QWORD)pSyscallParameters[1],
                (char*)pSyscallParameters[2],
                (QWORD)pSyscallParameters[3],
                (UM_HANDLE*)pSyscallParameters[4]
            );
            break;
        case SyscallIdDisableSyscalls:
            status = SyscallDisableSyscalls((BOOLEAN)pSyscallParameters[0]);
            break;
        case SyscallIdSetGlobalVariable:
            status = SyscallSetGlobalVariable(
                (char*)pSyscallParameters[0],
                (DWORD)pSyscallParameters[1],
                (QWORD)pSyscallParameters[2]
            );
            break;
        case SyscallIdGetGlobalVariable:
            status = SyscallGetGlobalVariable(
                (char*)pSyscallParameters[0],
                (DWORD)pSyscallParameters[1],
                (PQWORD)pSyscallParameters[2]
            );
            break;
        case SyscallIdMutexInit:
            status = SyscallMutexInit(
                (UM_HANDLE*)pSyscallParameters[0]
            );
            break;
        case SyscallIdMutexAcquire:
            status = SyscallMutexAcquire(
                (UM_HANDLE)pSyscallParameters[0]
            );
            break;
        case SyscallIdMutexRelease:
            status = SyscallMutexRelease(
                (UM_HANDLE)pSyscallParameters[0]
            );
            break;
        case SyscallIdMutexDestroy:
            status = SyscallMutexDestroy(
                (UM_HANDLE)pSyscallParameters[0]
            );
            break;
        case SyscallIdSwapOut:
            status = SyscallSwapOut(
                (PVOID)pSyscallParameters[0]
            );
            break;
        case SyscallIdMapZeroPage:
            status = SyscallMapZeroPage();
            break;
        case SyscallIdUnmapZeroPage:
            status = SyscallUnmapZeroPage();
            break;
        case SyscallIdVirtualAlloc:
            status = SyscallVirtualAlloc(
                (PVOID)pSyscallParameters[0],
                (QWORD)pSyscallParameters[1],
                (VMM_ALLOC_TYPE)pSyscallParameters[2],
                (PAGE_RIGHTS)pSyscallParameters[3],
                (UM_HANDLE)pSyscallParameters[4],
                (QWORD)pSyscallParameters[5],
                (PVOID*)pSyscallParameters[6]
            );
            break;
        // STUDENT TODO: implement the rest of the syscalls
        default:
            LOG_ERROR("Unimplemented syscall called from User-space!\n");
            status = STATUS_UNSUPPORTED;
            break;
        }

    }
    __finally
    {
        LOG_TRACE_USERMODE("Will set UM RAX to 0x%x\n", status);

        usermodeProcessorState->RegisterValues[RegisterRax] = status;

        CpuIntrSetState(INTR_OFF);
    }
}

// SyscallIdVirtualAlloc
//******************************************************************************
// Function:     SyscallVirtualAlloc
// Description:  Allocates a virtual address range for the current process.
//               This syscall ignores the Key parameter for shared memory.
//******************************************************************************
STATUS
SyscallVirtualAlloc(
    IN_OPT      PVOID                   BaseAddress,
    IN          QWORD                   Size,
    IN          VMM_ALLOC_TYPE          AllocType,
    IN          PAGE_RIGHTS             PageRights,
    IN_OPT      UM_HANDLE               FileHandle,
    IN_OPT      QWORD                   Key,
    OUT         PVOID*                  AllocatedAddress
    )
{
    STATUS status;
    PPROCESS pCurrentProcess;
    PVOID pAllocatedAddress;

    // Suppress unused parameter warnings - FileHandle and Key are ignored per requirement
    (void)FileHandle;
    (void)Key;

    if (AllocatedAddress == NULL)
    {
        LOG_ERROR("SyscallVirtualAlloc: AllocatedAddress pointer is NULL\n");
        return STATUS_INVALID_PARAMETER7;
    }

    if (Size == 0)
    {
        LOG_ERROR("SyscallVirtualAlloc: Size is 0\n");
        return STATUS_INVALID_PARAMETER2;
    }

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallVirtualAlloc: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that AllocatedAddress pointer is in user-mode space
    status = MmuIsBufferValid(AllocatedAddress, sizeof(PVOID), PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallVirtualAlloc: AllocatedAddress buffer validation failed\n");
        return status;
    }

    // Allocate the virtual memory region for the current process
    // Note: FileHandle and Key parameters are ignored as per requirement
    pAllocatedAddress = VmmAllocRegionEx(
        BaseAddress,
        Size,
        AllocType,
        PageRights,
        FALSE,                         // Uncacheable
        NULL,                           // FileObject
        NULL,                           // VaSpace
        NULL,                           // PagingData
        NULL                            // Mdl
    );

    if (pAllocatedAddress == NULL)
    {
        LOG_ERROR("SyscallVirtualAlloc: Failed to allocate virtual memory region of size 0x%llX\n", Size);
        return STATUS_MEMORY_CANNOT_BE_RESERVED;
    }

    // Write the allocated address back to user-mode
    *AllocatedAddress = pAllocatedAddress;
    LOG_TRACE_USERMODE("SyscallVirtualAlloc: Allocated virtual memory at 0x%llX, size 0x%llX\n", 
                       (QWORD)pAllocatedAddress, Size);

    return STATUS_SUCCESS;
}

// SyscallIdSwapOut
//******************************************************************************
// Function:     SyscallSwapOut
// Description:  Swaps a page at the given virtual address out to the swap
//               partition and unmaps the virtual address. When a page fault
//               occurs for this address, the page will be brought back in
//               from the swap partition.
//******************************************************************************
STATUS
SyscallSwapOut(
    IN      PVOID                   VirtualAddress
    )
{
    STATUS status;
    PPROCESS pCurrentProcess;
    PVOID alignedAddress;
    PFILE_OBJECT pSwapFile;
    PHYSICAL_ADDRESS pa;
    QWORD swapOffset;
    QWORD bytesWritten;

    if (VirtualAddress == NULL)
    {
        LOG_ERROR("SyscallSwapOut: VirtualAddress is NULL\n");
        return STATUS_INVALID_PARAMETER1;
    }

    alignedAddress = (PVOID)AlignAddressLower(VirtualAddress, PAGE_SIZE);
    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallSwapOut: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    pSwapFile = IomuGetSwapFile();
    if (pSwapFile == NULL)
    {
        LOG_ERROR("SyscallSwapOut: System has no swap file!\n");
        return STATUS_UNSUPPORTED;
    }

    // Get physical address of the page
    pa = MmuGetPhysicalAddressEx(alignedAddress,
                                 pCurrentProcess->PagingData,
                                 NULL);
    if (pa == NULL)
    {
        LOG_ERROR("SyscallSwapOut: Failed to retrieve physical address of 0x%llX\n", (QWORD)alignedAddress);
        return STATUS_MEMORY_CANNOT_BE_RESERVED;
    }

    // Use offset 0 in the swap file for the first slot
    swapOffset = 0;

    // Write the page to the swap file at offset 0
    status = IoWriteFile(pSwapFile,
                         PAGE_SIZE,
                         &swapOffset,
                         alignedAddress,
                         &bytesWritten);
    if (!SUCCEEDED(status))
    {
        LOG_FUNC_ERROR("IoWriteFile", status);
        return status;
    }

    if (bytesWritten != PAGE_SIZE)
    {
        LOG_ERROR("SyscallSwapOut: Failed to write full page to swap file. Expected %u, got %u\n", PAGE_SIZE, bytesWritten);
        return STATUS_UNSUCCESSFUL;
    }

    // Unmap the virtual address from physical memory
    MmuUnmapMemoryEx(alignedAddress,
                     PAGE_SIZE,
                     TRUE,       // Release the physical memory
                     pCurrentProcess->PagingData);

    LOG_TRACE_USERMODE("SyscallSwapOut: Successfully swapped out page at 0x%llX (PA: 0x%llX) to swap offset 0x%llX\n",
                       (QWORD)alignedAddress, (QWORD)pa, swapOffset);

    return STATUS_SUCCESS;
}

void
SyscallPreinitSystem(
    void
    )
{
    _SyscallPreinitGlobalVariables();
}

STATUS
SyscallInitSystem(
    void
    )
{
    return STATUS_SUCCESS;
}

STATUS
SyscallUninitSystem(
    void
    )
{
    return STATUS_SUCCESS;
}

void
SyscallCpuInit(
    void
    )
{
    IA32_STAR_MSR_DATA starMsr;
    WORD kmCsSelector;
    WORD umCsSelector;

    memzero(&starMsr, sizeof(IA32_STAR_MSR_DATA));

    kmCsSelector = GdtMuGetCS64Supervisor();
    ASSERT(kmCsSelector + 0x8 == GdtMuGetDS64Supervisor());

    umCsSelector = GdtMuGetCS32Usermode();
    /// DS64 is the same as DS32
    ASSERT(umCsSelector + 0x8 == GdtMuGetDS32Usermode());
    ASSERT(umCsSelector + 0x10 == GdtMuGetCS64Usermode());

    // Syscall RIP <- IA32_LSTAR
    AsmWriteMsr(IA32_LSTAR, (QWORD) SyscallEntry);

    LOG_TRACE_USERMODE("Successfully set LSTAR to 0x%X\n", (QWORD) SyscallEntry);

    // Syscall RFLAGS <- RFLAGS & ~(IA32_FMASK)
    AsmWriteMsr(IA32_FMASK, RFLAGS_INTERRUPT_FLAG_BIT);

    LOG_TRACE_USERMODE("Successfully set FMASK to 0x%X\n", RFLAGS_INTERRUPT_FLAG_BIT);

    // Syscall CS.Sel <- IA32_STAR[47:32] & 0xFFFC
    // Syscall DS.Sel <- (IA32_STAR[47:32] + 0x8) & 0xFFFC
    starMsr.SyscallCsDs = kmCsSelector;

    // Sysret CS.Sel <- (IA32_STAR[63:48] + 0x10) & 0xFFFC
    // Sysret DS.Sel <- (IA32_STAR[63:48] + 0x8) & 0xFFFC
    starMsr.SysretCsDs = umCsSelector;

    AsmWriteMsr(IA32_STAR, starMsr.Raw);

    LOG_TRACE_USERMODE("Successfully set STAR to 0x%X\n", starMsr.Raw);
}

// SyscallIdIdentifyVersion
STATUS
SyscallValidateInterface(
    IN  SYSCALL_IF_VERSION          InterfaceVersion
)
{
    LOG_TRACE_USERMODE("Will check interface version 0x%x from UM against 0x%x from KM\n",
        InterfaceVersion, SYSCALL_IF_VERSION_KM);

    if (InterfaceVersion != SYSCALL_IF_VERSION_KM)
    {
        LOG_ERROR("Usermode interface 0x%x incompatible with KM!\n", InterfaceVersion);
        return STATUS_INCOMPATIBLE_INTERFACE;
    }

    return STATUS_SUCCESS;
}

STATUS
SyscallProcessExit(
    IN      STATUS                  ExitStatus
)
{
    PPROCESS Process;
    Process = GetCurrentProcess();
    Process->TerminationStatus = ExitStatus;
    ProcessTerminate(Process);
    return STATUS_SUCCESS;
}

STATUS
SyscallThreadExit(
    IN  STATUS                      ExitStatus
)
{
    ThreadExit(ExitStatus);
    return STATUS_SUCCESS;
}

STATUS
SyscallFileWrite(
    IN  UM_HANDLE                   FileHandle,
    IN_READS_BYTES(BytesToWrite)
    PVOID                       Buffer,
    IN  QWORD                       BytesToWrite,
    OUT QWORD* BytesWritten
)
{
    STATUS status;
    PPROCESS pProcess;

    // IMPLEMENTATION: Write to UM_FILE_HANDLE_STDOUT syscall
    // Purpose: Allow user programs to write to standard output
    // Parameters:
    //   - FileHandle: UM_FILE_HANDLE_STDOUT for stdout, or file handle for file write
    //   - Buffer: User-mode buffer containing data to write
    //   - BytesToWrite: Number of bytes to write
    //   - BytesWritten: Output - actual bytes written
    // Returns: STATUS_SUCCESS on success, error status otherwise
    //
    // Implementation notes:
    // - For STDOUT: Writes directly to kernel log output
    // - For file handles: Would implement file I/O (not in basic version)
    // - Validates buffer is in user-mode address space
    // - Validates BytesWritten pointer is not NULL
    // - Returns number of bytes written

    if (BytesWritten == NULL) {
        LOG_TRACE_USERMODE("SyscallFileWrite: BytesWritten pointer is NULL\n");
        return STATUS_UNSUCCESSFUL;
    }

    pProcess = GetCurrentProcess();
    if (pProcess == NULL) {
        LOG_ERROR("SyscallFileWrite: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that the buffer is in user-mode address space
    status = MmuIsBufferValid(Buffer, (DWORD)BytesToWrite, PAGE_RIGHTS_READ, pProcess);
    if (!SUCCEEDED(status)) {
        LOG_FUNC_ERROR("MmuIsBufferValid", status);
        *BytesWritten = 0;
        return status;
    }

    if (FileHandle == UM_FILE_HANDLE_STDOUT) {
        // IMPLEMENTATION: Write to stdout
        // For basic implementation, output goes to kernel log
        // Format: [ProcessName]: <output>
        
        // Write the buffer to stdout via kernel logging
        // Output is formatted with process name prefix
        LOGP("[%s]: %.*s", ProcessGetName(NULL), (int)BytesToWrite, (char*)Buffer);
        
        *BytesWritten = BytesToWrite;
        LOG_TRACE_USERMODE("SyscallFileWrite: Wrote %llu bytes to STDOUT\n", BytesToWrite);
        return STATUS_SUCCESS;
    }

    // For other file handles: Not implemented in basic version
    // Future implementation would handle actual file I/O
    LOG_TRACE_USERMODE("SyscallFileWrite: File I/O not implemented for handle 0x%llx\n", (QWORD)FileHandle);
    *BytesWritten = 0;
    return STATUS_UNSUPPORTED;
}

STATUS
SyscallMemset(
    OUT_WRITES(BytesToWrite)        PBYTE Address,
    IN                              DWORD BytesToWrite,
    IN                              BYTE  ValueToWrite
)
{
    STATUS status;
    PPROCESS pProcess;

    // IMPLEMENTATION: Memory set syscall with pointer validation
    // Purpose: Allow user programs to fill memory regions with a specific byte value
    // Parameters:
    //   - Address: User-mode virtual address to start filling
    //   - BytesToWrite: Number of bytes to fill
    //   - ValueToWrite: Byte value to fill with
    // Returns: STATUS_SUCCESS on success, error status if validation fails
    //
    // Validation:
    // - Address must not be NULL
    // - Address and range must be in user-mode address space
    // - Address and range must be writable (have PAGE_RIGHTS_WRITE)
    // - Must belong to current process

    LOG_TRACE_USERMODE("SyscallMemset called: Address=0x%X, BytesToWrite=%u, ValueToWrite=0x%X\n",
                       Address, BytesToWrite, ValueToWrite);

    // Validate Address pointer
    if (Address == NULL) {
        LOG_ERROR("SyscallMemset: Address is NULL\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Check for integer overflow in BytesToWrite
    if (BytesToWrite == 0) {
        LOG_TRACE_USERMODE("SyscallMemset: BytesToWrite is 0, nothing to do\n");
        return STATUS_SUCCESS;
    }

    pProcess = GetCurrentProcess();
    if (pProcess == NULL) {
        LOG_ERROR("SyscallMemset: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // CRITICAL: Validate that the buffer is in user-mode address space and is writable
    // This prevents user programs from writing to kernel memory
    status = MmuIsBufferValid(Address, (DWORD)BytesToWrite, PAGE_RIGHTS_WRITE, pProcess);
    if (!SUCCEEDED(status)) {
        LOG_ERROR("SyscallMemset: Buffer validation failed at address 0x%X for %u bytes\n",
                  Address, BytesToWrite);
        LOG_FUNC_ERROR("MmuIsBufferValid", status);
        return status;
    }

    LOG_TRACE_USERMODE("SyscallMemset: Buffer validation successful, filling memory\n");

    // Perform the memset operation
    // At this point, we know the entire buffer is valid and writable in user-mode
    memset(Address, ValueToWrite, BytesToWrite);

    LOG_TRACE_USERMODE("SyscallMemset: Successfully filled %u bytes with value 0x%X\n",
                       BytesToWrite, ValueToWrite);
    return STATUS_SUCCESS;
}

STATUS
SyscallDisableSyscalls(
    IN      BOOLEAN     Disable
    )
{
    PPROCESS pProcess = GetCurrentProcess();

    ASSERT(pProcess != NULL);

    LOG_TRACE_USERMODE("SyscallDisableSyscalls called: Disable=%u\n", Disable);

    // Set the SyscallsDisabled flag for the current process
    pProcess->SyscallsDisabled = Disable;

    if (Disable)
    {
        LOG_WARNING("SyscallDisableSyscalls: All syscalls disabled for process %s (PID 0x%X)\n",
                    ProcessGetName(pProcess), pProcess->Id);
    }
    else
    {
        LOG_WARNING("SyscallDisableSyscalls: All syscalls re-enabled for process %s (PID 0x%X)\n",
                    ProcessGetName(pProcess), pProcess->Id);
    }

    return STATUS_SUCCESS;
}

STATUS
SyscallSetGlobalVariable(
    IN_READS_Z(VarLength)           char*   VariableName,
    IN                              DWORD   VarLength,
    IN                              QWORD   Value
    )
{
    PPROCESS pProcess;
    INTR_STATE oldState;
    PGLOBAL_VARIABLE pVar = NULL;
    PLIST_ENTRY pEntry = NULL;
    STATUS status = STATUS_SUCCESS;

    // Validate parameters
    if (VariableName == NULL)
    {
        LOG_ERROR("SyscallSetGlobalVariable: VariableName is NULL\n");
        return STATUS_INVALID_PARAMETER1;
    }

    if (VarLength == 0 || VarLength > GLOBAL_VAR_MAX_NAME_LENGTH)
    {
        LOG_ERROR("SyscallSetGlobalVariable: Invalid VarLength %u\n", VarLength);
        return STATUS_INVALID_PARAMETER2;
    }

    pProcess = GetCurrentProcess();
    if (pProcess == NULL)
    {
        LOG_ERROR("SyscallSetGlobalVariable: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that the variable name is in user-mode address space
    status = MmuIsBufferValid((PVOID)VariableName, VarLength, PAGE_RIGHTS_READ, pProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallSetGlobalVariable: VariableName buffer validation failed\n");
        return status;
    }

    LockAcquire(&g_GlobalVars.Lock, &oldState);

    __try
    {
        // Search for existing variable with same name
        for (pEntry = g_GlobalVars.VariableList.Flink;
             pEntry != &g_GlobalVars.VariableList;
             pEntry = pEntry->Flink)
        {
            pVar = CONTAINING_RECORD(pEntry, GLOBAL_VARIABLE, ListEntry);
            
            if (strcmp(pVar->VarName, VariableName) == 0)
            {
                // Found existing variable, update its value
                pVar->Value = Value;
                LOG_TRACE_USERMODE("SyscallSetGlobalVariable: Updated variable '%s' to 0x%llX\n", 
                                   VariableName, Value);
                __leave;
            }
        }

        // Variable doesn't exist, check if we can add a new one
        if (g_GlobalVars.VariableCount >= GLOBAL_VAR_MAX_VARIABLES)
        {
            LOG_ERROR("SyscallSetGlobalVariable: Maximum number of global variables reached\n");
            status = STATUS_HEAP_INSUFFICIENT_RESOURCES;
            __leave;
        }

        // Allocate new variable entry
        pVar = (PGLOBAL_VARIABLE)ExAllocatePoolWithTag(PoolAllocateZeroMemory, 
                                                       sizeof(GLOBAL_VARIABLE), 
                                                       HEAP_TAG_GLOBAL_VAR, 
                                                       0);
        if (pVar == NULL)
        {
            LOG_ERROR("SyscallSetGlobalVariable: Failed to allocate memory for new variable\n");
            status = STATUS_HEAP_INSUFFICIENT_RESOURCES;
            __leave;
        }

        // Copy variable name
        strncpy(pVar->VarName, VariableName, GLOBAL_VAR_MAX_NAME_LENGTH - 1);
        pVar->VarName[GLOBAL_VAR_MAX_NAME_LENGTH - 1] = '\0';
        pVar->Value = Value;

        // Add to list
        InsertTailList(&g_GlobalVars.VariableList, &pVar->ListEntry);
        g_GlobalVars.VariableCount++;

        LOG_TRACE_USERMODE("SyscallSetGlobalVariable: Created new variable '%s' with value 0x%llX\n",
                           VariableName, Value);
    }
    __finally
    {
        LockRelease(&g_GlobalVars.Lock, oldState);
    }

    return status;
}

STATUS
SyscallGetGlobalVariable(
    IN_READS_Z(VarLength)           char*   VariableName,
    IN                              DWORD   VarLength,
    OUT                             PQWORD  Value
    )
{
    PPROCESS pProcess;
    INTR_STATE oldState;
    PGLOBAL_VARIABLE pVar = NULL;
    PLIST_ENTRY pEntry = NULL;
    STATUS status = STATUS_ELEMENT_NOT_FOUND;

    // Validate parameters
    if (VariableName == NULL)
    {
        LOG_ERROR("SyscallGetGlobalVariable: VariableName is NULL\n");
        return STATUS_INVALID_PARAMETER1;
    }

    if (VarLength == 0 || VarLength > GLOBAL_VAR_MAX_NAME_LENGTH)
    {
        LOG_ERROR("SyscallGetGlobalVariable: Invalid VarLength %u\n", VarLength);
        return STATUS_INVALID_PARAMETER2;
    }

    if (Value == NULL)
    {
        LOG_ERROR("SyscallGetGlobalVariable: Value pointer is NULL\n");
        return STATUS_INVALID_PARAMETER3;
    }

    pProcess = GetCurrentProcess();
    if (pProcess == NULL)
    {
        LOG_ERROR("SyscallGetGlobalVariable: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that the variable name is in user-mode address space
    status = MmuIsBufferValid((PVOID)VariableName, VarLength, PAGE_RIGHTS_READ, pProcess);

    // Validate that the value pointer is in user-mode address space and writable
    status = MmuIsBufferValid(Value, sizeof(QWORD), PAGE_RIGHTS_WRITE, pProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallGetGlobalVariable: Value buffer validation failed\n");
        return status;
    }

    LockAcquire(&g_GlobalVars.Lock, &oldState);

    __try
    {
        // Search for variable with matching name (case-sensitive)
        for (pEntry = g_GlobalVars.VariableList.Flink;
             pEntry != &g_GlobalVars.VariableList;
             pEntry = pEntry->Flink)
        {
            pVar = CONTAINING_RECORD(pEntry, GLOBAL_VARIABLE, ListEntry);
            
            if (strcmp(pVar->VarName, VariableName) == 0)
            {
                // Found the variable, copy its value
                *Value = pVar->Value;
                status = STATUS_SUCCESS;
                LOG_TRACE_USERMODE("SyscallGetGlobalVariable: Found variable '%s' with value 0x%llX\n",
                                   VariableName, pVar->Value);
                __leave;
            }
        }

        // Variable not found
        status = STATUS_ELEMENT_NOT_FOUND;
        LOG_TRACE_USERMODE("SyscallGetGlobalVariable: Variable '%s' not found\n", VariableName);
    }
    __finally
    {
        LockRelease(&g_GlobalVars.Lock, oldState);
    }

    return status;
}

STATUS
SyscallProcessCreate(
    IN_READS_Z(PathLength)
                char*               ProcessPath,
    IN          QWORD               PathLength,
    IN_READS_OPT_Z(ArgLength)
                char*               Arguments,
    IN          QWORD               ArgLength,
    OUT         UM_HANDLE*          ProcessHandle
)
{
    STATUS status;
    PPROCESS pNewProcess;
    PPROCESS pCurrentProcess;
    char* pPathBuffer;
    char* pArgumentsBuffer;

    LOG_TRACE_USERMODE("SyscallProcessCreate called\n");

    // Validate output handle pointer
    if (ProcessHandle == NULL) {
        LOG_ERROR("SyscallProcessCreate: ProcessHandle pointer is NULL\n");
        return STATUS_INVALID_PARAMETER5;
    }

    // Validate path pointer and length
    if (ProcessPath == NULL || PathLength == 0) {
        LOG_ERROR("SyscallProcessCreate: ProcessPath is NULL or PathLength is 0\n");
        return STATUS_INVALID_PARAMETER1;
    }

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL) {
        LOG_ERROR("SyscallProcessCreate: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that ProcessPath is in user-mode address space
    status = MmuIsBufferValid((PBYTE)ProcessPath, (DWORD)PathLength, PAGE_RIGHTS_READ, pCurrentProcess);
    if (!SUCCEEDED(status)) {
        LOG_FUNC_ERROR("MmuIsBufferValid for ProcessPath", status);
        return status;
    }

    // Validate that Arguments is in user-mode address space (if provided)
    if (Arguments != NULL && ArgLength > 0) {
        status = MmuIsBufferValid((PBYTE)Arguments, (DWORD)ArgLength, PAGE_RIGHTS_READ, pCurrentProcess);
        if (!SUCCEEDED(status)) {
            LOG_FUNC_ERROR("MmuIsBufferValid for Arguments", status);
            return status;
        }
    }

    // Validate that ProcessHandle pointer is in user-mode address space
    status = MmuIsBufferValid((PBYTE)ProcessHandle, sizeof(UM_HANDLE), PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status)) {
        LOG_FUNC_ERROR("MmuIsBufferValid for ProcessHandle pointer", status);
        return status;
    }

    // Allocate kernel buffers for path and arguments
    // We need to copy the user-mode buffers to kernel space for ProcessCreate
    pPathBuffer = ExAllocatePoolWithTag(PoolAllocateZeroMemory, PathLength + 1, HEAP_TEMP_TAG, 0);
    if (pPathBuffer == NULL) {
        LOG_FUNC_ERROR_ALLOC("ExAllocatePoolWithTag for PathBuffer", PathLength + 1);
        return STATUS_HEAP_INSUFFICIENT_RESOURCES;
    }

    // Copy path from user-mode to kernel buffer
    memcpy(pPathBuffer, ProcessPath, PathLength);
    pPathBuffer[PathLength] = '\0';  // Null-terminate

    pArgumentsBuffer = NULL;
    if (Arguments != NULL && ArgLength > 0) {
        pArgumentsBuffer = ExAllocatePoolWithTag(PoolAllocateZeroMemory, ArgLength + 1, HEAP_TEMP_TAG, 0);
        if (pArgumentsBuffer == NULL) {
            LOG_FUNC_ERROR_ALLOC("ExAllocatePoolWithTag for ArgumentsBuffer", ArgLength + 1);
            ExFreePoolWithTag(pPathBuffer, HEAP_TEMP_TAG);
            return STATUS_HEAP_INSUFFICIENT_RESOURCES;
        }
        memcpy(pArgumentsBuffer, Arguments, ArgLength);
        pArgumentsBuffer[ArgLength] = '\0';  // Null-terminate
    }

    __try
    {
        // Call kernel ProcessCreate function
        status = ProcessCreate(pPathBuffer, pArgumentsBuffer, &pNewProcess);
        if (!SUCCEEDED(status)) {
            LOG_FUNC_ERROR("ProcessCreate", status);
            __leave;
        }

        LOG_TRACE_USERMODE("ProcessCreate succeeded, new process PID = 0x%X\n", pNewProcess->Id);

        // Return the process handle (which is the PID) to user-mode
        *ProcessHandle = (UM_HANDLE)pNewProcess->Id;

        // Dereference the process (we got a reference from ProcessCreate)
        ProcessCloseHandle(pNewProcess);

        LOG_TRACE_USERMODE("SyscallProcessCreate: Created process with PID 0x%llx\n", *ProcessHandle);
    }
    __finally
    {
        // Free kernel buffers
        if (pPathBuffer != NULL) {
            ExFreePoolWithTag(pPathBuffer, HEAP_TEMP_TAG);
        }
        if (pArgumentsBuffer != NULL) {
            ExFreePoolWithTag(pArgumentsBuffer, HEAP_TEMP_TAG);
        }
    }

    return status;
}

// SyscallIdMutexInit
//******************************************************************************
// Function:     SyscallMutexInit
// Description:  Initializes a new mutex synchronization primitive. The mutex
//               is allocated from kernel pool and a user-mode handle (pointer)
//               is returned. The caller is responsible for freeing the mutex
//               using SyscallMutexDestroy.
//******************************************************************************
STATUS
SyscallMutexInit(
    OUT         UM_HANDLE*          Mutex
    )
{
    STATUS status;
    PPROCESS pCurrentProcess;
    PMUTEX pMutex;

    if (Mutex == NULL)
    {
        LOG_ERROR("SyscallMutexInit: Mutex pointer is NULL\n");
        return STATUS_INVALID_PARAMETER1;
    }

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallMutexInit: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // Validate that Mutex pointer is in user-mode space
    status = MmuIsBufferValid(Mutex, sizeof(UM_HANDLE), PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallMutexInit: Mutex buffer validation failed\n");
        return status;
    }

    // Allocate memory for the mutex
    pMutex = (PMUTEX)ExAllocatePoolWithTag(PoolAllocateZeroMemory, sizeof(MUTEX), HEAP_TAG_MUTEX, 0);
    if (pMutex == NULL)
    {
        LOG_ERROR("SyscallMutexInit: Failed to allocate memory for mutex\n");
        return STATUS_HEAP_INSUFFICIENT_RESOURCES;
    }

    // Initialize the mutex as non-recursive
    MutexInit(pMutex, FALSE);

    // Return the mutex pointer as a handle
    *Mutex = (UM_HANDLE)pMutex;
    LOG_TRACE_USERMODE("SyscallMutexInit: Created new mutex at 0x%llX\n", (QWORD)pMutex);

    return STATUS_SUCCESS;
}

// SyscallIdMutexAcquire
//******************************************************************************
// Function:     SyscallMutexAcquire
// Description:  Acquires ownership of a mutex. If the mutex is already owned
//               by another thread, the caller will block until the mutex is
//               released.
//******************************************************************************
STATUS
SyscallMutexAcquire(
    IN       UM_HANDLE          Mutex
    )
{
    STATUS status;
    PMUTEX pMutex;
    PPROCESS pCurrentProcess;

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallMutexAcquire: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // The UM_HANDLE is directly a pointer to the mutex
    pMutex = (PMUTEX)Mutex;

    // Validate that the pointer points to valid user-mode memory
    status = MmuIsBufferValid(pMutex, sizeof(MUTEX), PAGE_RIGHTS_READ | PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallMutexAcquire: Invalid mutex handle 0x%llX\n", Mutex);
        return status;
    }

    // Acquire the mutex
    MutexAcquire(pMutex);
    LOG_TRACE_USERMODE("SyscallMutexAcquire: Acquired mutex at 0x%llX\n", Mutex);

    return STATUS_SUCCESS;
}

// SyscallIdMutexRelease
//******************************************************************************
// Function:     SyscallMutexRelease
// Description:  Releases ownership of a mutex previously acquired via
//               SyscallMutexAcquire.
//******************************************************************************
STATUS
SyscallMutexRelease(
    IN       UM_HANDLE          Mutex
    )
{
    STATUS status;
    PMUTEX pMutex;
    PPROCESS pCurrentProcess;

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallMutexRelease: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // The UM_HANDLE is directly a pointer to the mutex
    pMutex = (PMUTEX)Mutex;

    // Validate that the pointer points to valid user-mode memory
    status = MmuIsBufferValid(pMutex, sizeof(MUTEX), PAGE_RIGHTS_READ | PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallMutexRelease: Invalid mutex handle 0x%llX\n", Mutex);
        return status;
    }

    // Release the mutex
    MutexRelease(pMutex);
    LOG_TRACE_USERMODE("SyscallMutexRelease: Released mutex at 0x%llX\n", Mutex);

    return STATUS_SUCCESS;
}

// SyscallIdMutexDestroy
//******************************************************************************
// Function:     SyscallMutexDestroy
// Description:  Destroys a mutex synchronization primitive and frees
//               associated kernel resources.
//******************************************************************************
STATUS
SyscallMutexDestroy(
    IN       UM_HANDLE          Mutex
    )
{
    STATUS status;
    PMUTEX pMutex;
    PPROCESS pCurrentProcess;

    pCurrentProcess = GetCurrentProcess();
    if (pCurrentProcess == NULL)
    {
        LOG_ERROR("SyscallMutexDestroy: Failed to get current process\n");
        return STATUS_UNSUCCESSFUL;
    }

    // The UM_HANDLE is directly a pointer to the mutex
    pMutex = (PMUTEX)Mutex;

    // Validate that the pointer points to valid user-mode memory
    status = MmuIsBufferValid(pMutex, sizeof(MUTEX), PAGE_RIGHTS_READ | PAGE_RIGHTS_WRITE, pCurrentProcess);
    if (!SUCCEEDED(status))
    {
        LOG_ERROR("SyscallMutexDestroy: Invalid mutex handle 0x%llX\n", Mutex);
        return status;
    }

    // Destroy the mutex
    MutexDestroy(pMutex);
    ExFreePoolWithTag((PVOID)pMutex, HEAP_TAG_MUTEX);
    LOG_TRACE_USERMODE("SyscallMutexDestroy: Destroyed mutex at 0x%llX\n", Mutex);

    return STATUS_SUCCESS;
}

// STUDENT TODO: implement the rest of the syscalls

STATUS
SyscallMapZeroPage(
    void
    )
{
    PTHREAD pThread;
    PPROCESS pProcess;

    pThread = GetCurrentThread();
    ASSERT(pThread != NULL);

    pProcess = pThread->Process;
    ASSERT(pProcess != NULL);

    // Mark page zero as valid for lazy allocation
    pProcess->ZeroPageMapped = TRUE;

    LOG_TRACE_THREAD("Page zero marked as mapped for process [%s]\n", pProcess->ProcessName);

    return STATUS_SUCCESS;
}

STATUS
SyscallUnmapZeroPage(
    void
    )
{
    PTHREAD pThread;
    PPROCESS pProcess;

    pThread = GetCurrentThread();
    ASSERT(pThread != NULL);

    pProcess = pThread->Process;
    ASSERT(pProcess != NULL);

    // Mark page zero as invalid
    pProcess->ZeroPageMapped = FALSE;

    LOG_TRACE_THREAD("Page zero marked as unmapped for process [%s]\n", pProcess->ProcessName);

    return STATUS_SUCCESS;
}
