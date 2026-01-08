#pragma once

// SyscallIdIdentifyVersion
//******************************************************************************
// Function:     SyscallValidateInterface
// Description:  Validates that the kernel is at the same system call interface
//               version as the user land counterpart.
// Returns:      STATUS - STATUS_SUCCESS if InterfaceVersion is equal to
//               SYSCALL_IF_VERSION_KM.
// Parameter:    IN SYSCALL_IF_VERSION InterfaceVersion
//******************************************************************************
STATUS
SyscallValidateInterface(
    IN  SYSCALL_IF_VERSION          InterfaceVersion
    );

// SyscallIdThreadExit
//******************************************************************************
// Function:     SyscallThreadExit
// Description:  Causes the executing thread to exit with ExitStatus.
// Returns:      STATUS
// Parameter:    IN STATUS ExitStatus
//******************************************************************************
STATUS
SyscallThreadExit(
    IN      STATUS                  ExitStatus
    );

// SyscallIdThreadCreate
//******************************************************************************
// Function:     SyscallThreadCreate
// Description:  Creates a new thread in the context of the current process to
//               execute StartFunction with context Context.
// Returns:      STATUS
// Parameter:    IN PFUNC_ThreadStart StartFunction
// Parameter:    IN_OPT PVOID Context
// Parameter:    OUT UM_HANDLE* ThreadHandle - user handle to the newly created
//               thread.
//******************************************************************************
STATUS
SyscallThreadCreate(
    IN      PFUNC_ThreadStart       StartFunction,
    IN_OPT  PVOID                   Context,
    OUT     UM_HANDLE*              ThreadHandle
    );

// SyscallIdThreadGetTid
//******************************************************************************
// Function:     SyscallThreadGetTid
// Description:  Returns the thread ID for ThreadHandle. If ThreadHandle is
//               UM_INVALID_HANDLE_VALUE the TID of the current thread is
//               retrieved.
// Returns:      STATUS
// Parameter:    IN_OPT UM_HANDLE ThreadHandle
// Parameter:    OUT TID * ThreadId
//******************************************************************************
STATUS
SyscallThreadGetTid(
    IN_OPT  UM_HANDLE               ThreadHandle,
    OUT     TID*                    ThreadId
    );

// SyscallIdThreadWaitForTermination
//******************************************************************************
// Function:     SyscallThreadWaitForTermination
// Description:  Waits for process ThreadHandle to terminate and returns the
//               termination status in TerminationStatus.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE ThreadHandle
// Parameter:    OUT STATUS * TerminationStatus
//******************************************************************************
STATUS
SyscallThreadWaitForTermination(
    IN      UM_HANDLE               ThreadHandle,
    OUT     STATUS*                 TerminationStatus
    );

// SyscallIdThreadCloseHandle
//******************************************************************************
// Function:     SyscallThreadCloseHandle
// Description:  Closes the handle to ThreadHandle.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE ThreadHandle
//******************************************************************************
STATUS
SyscallThreadCloseHandle(
    IN      UM_HANDLE               ThreadHandle
    );

// SyscallIdProcessExit
//******************************************************************************
// Function:     SyscallProcessExit
// Description:  Terminates the currently executing process with ExitStatus
//               status.
// Returns:      STATUS
// Parameter:    IN STATUS ExitStatus
//******************************************************************************
STATUS
SyscallProcessExit(
    IN      STATUS                  ExitStatus
    );

// SyscallIdProcessCreate
//******************************************************************************
// Function:     SyscallProcessCreate
// Description:  Creates a new process to execute the code from ProcessPath with
//               arguments Arguments.
// Returns:      STATUS
// Parameter:    IN_READS_Z(PathLength) char* ProcessPath - the process path may
//               be a absolute path (starting with X:\) or a relative path to
//               %SYSTEMDRIVE%\APPLIC~1\.
// Parameter:    IN DWORD PathLength
// Parameter:    IN_READS_OPT_Z(ArgLength) char* Arguments - may be NULL
// Parameter:    IN DWORD ArgLength
// Parameter:    OUT UM_HANDLE* ProcessHandle - user handle to the newly created
//               process.
//
// The following usage examples are valid
// Spawn a process to execute the file found at %SYSTEMDRIVE%\APPLIC~1\App.exe
// SyscallProcessCreate("App.exe", sizeof("App.exe"), NULL, 0, &handle);
//
// Spawn a process to execute the file found at D:\Sample.exe
// SyscallProcessCreate("D:\Sample.exe", sizeof("D:\Sample.exe"), NULL, 0, &handle);
//******************************************************************************
STATUS
SyscallProcessCreate(
    IN_READS_Z(PathLength)
                char*               ProcessPath,
    IN          QWORD               PathLength,
    IN_READS_OPT_Z(ArgLength)
                char*               Arguments,
    IN          QWORD               ArgLength,
    OUT         UM_HANDLE*          ProcessHandle
    );

// SyscallIdProcessGetPid
//******************************************************************************
// Function:     SyscallProcessGetPid
// Description:  Retrieves the process identifier for ProcessHandle. If the
//               handle value is UM_INVALID_HANDLE_VALUE the PID for the
//               executing process will be returned.
// Returns:      STATUS
// Parameter:    IN_OPT UM_HANDLE ProcessHandle
// Parameter:    OUT PID * ProcessId
//******************************************************************************
STATUS
SyscallProcessGetPid(
    IN_OPT  UM_HANDLE               ProcessHandle,
    OUT     PID*                    ProcessId
    );

// SyscallIdProcessWaitForTermination
//******************************************************************************
// Function:     SyscallProcessWaitForTermination
// Description:  Waits for process ProcessHandle to terminate and returns the
//               termination status in TerminationStatus.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE ProcessHandle
// Parameter:    OUT STATUS * TerminationStatus
//******************************************************************************
STATUS
SyscallProcessWaitForTermination(
    IN      UM_HANDLE               ProcessHandle,
    OUT     STATUS*                 TerminationStatus
    );

// SyscallIdProcessCloseHandle
//******************************************************************************
// Function:     SyscallProcessCloseHandle
// Description:  Closes the handle to ProcessHandle.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE ProcessHandle
//******************************************************************************
STATUS
SyscallProcessCloseHandle(
    IN      UM_HANDLE               ProcessHandle
    );

// SyscallIdVirtualAlloc
//******************************************************************************
// Function:     SyscallVirtualAlloc
// Description:  Allocates a virtual address range, this can be used for mapping
//               a file in memory by specifying a valid FileHandle. When Key is
//               non-zero this creates or accesses an already existing shared
//               memory range.
// Returns:      STATUS
// Parameter:    IN_OPT PVOID BaseAddress - Provides a hint on where to place
//                                          the virtual allocation.
// Parameter:    IN QWORD Size
// Parameter:    IN VMM_ALLOC_TYPE AllocType
// Parameter:    IN PAGE_RIGHTS PageRights
// Parameter:    IN_OPT UM_HANDLE FileHandle - When non-NULL the range will be
//                                             backed up by a file.
// Parameter:    IN_OPT QWORD Key - When non-zero creates or accesses a system
//                                  wide shared memory region.
// Parameter:    OUT PVOID* AllocatedAddress - The virtual address allocated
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
    );

// SyscallIdVirtualFree
//******************************************************************************
// Function:     SyscallVirtualFree
// Description:  Frees a previously allocated virtual address range.
// Returns:      STATUS
// Parameter:    IN PVOID Address
// Parameter:    QWORD Size
// Parameter:    IN VMM_FREE_TYPE FreeType
//******************************************************************************
STATUS
SyscallVirtualFree(
    IN          PVOID                   Address,
    _When_(VMM_FREE_TYPE_RELEASE == FreeType, _Reserved_)
    _When_(VMM_FREE_TYPE_RELEASE != FreeType, IN)
                QWORD                   Size,
    IN          VMM_FREE_TYPE           FreeType
    );

// SyscallIdFileCreate
//******************************************************************************
// Function:     SyscallFileCreate
// Description:  Depending on the Create parameter creates a new file or opens
//               an existing one.
// Returns:      STATUS
// Parameter:    IN_READS_Z(PathLength) char* path  the file path may
//               be a absolute path (starting with X:\) or a relative path to
//               %SYSTEMDRIVE%\.
// Parameter:    IN DWORD PathLength
// Parameter:    IN BOOLEAN Directory
// Parameter:    IN BOOLEAN Create
// Parameter:    OUT UM_HANDLE* FileHandle
//
// The following usage examples are valid
// Open the file found at %SYSTEMDRIVE%\myfile
// SyscallFileCreate("myfile", sizeof("myfile"), FALSE, FALSE, &handle);
//
// Create a new directory on partition E:\ named new_dir
// SyscallFileCreate("E:\new_dir", sizeof("E:\new_dir"), TRUE, TRUE, &handle);
//******************************************************************************
STATUS
SyscallFileCreate(
    IN_READS_Z(PathLength)
                char*                   Path,
    IN          QWORD                   PathLength,
    IN          BOOLEAN                 Directory,
    IN          BOOLEAN                 Create,
    OUT         UM_HANDLE*              FileHandle
    );

// SyscallIdFileClose
//******************************************************************************
// Function:     SyscallFileClose
// Description:  Closes a previously opened file.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE FileHandle
//******************************************************************************
STATUS
SyscallFileClose(
    IN          UM_HANDLE               FileHandle
    );

// SyscallIdFileRead
//******************************************************************************
// Function:     SyscallFileRead
// Description:  Reads the content of file FileHandle into Buffer.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE FileHandle
// Parameter:    OUT_WRITES_BYTES(BytesToRead) PVOID Buffer
// Parameter:    IN QWORD BytesToRead - Bytes to read.
// Parameter:    OUT QWORD * BytesRead - Actualy number of bytes read from the
//               file. This value may be lower than BytesToRead if the EOF was
//               detected.
//******************************************************************************
STATUS
SyscallFileRead(
    IN  UM_HANDLE                   FileHandle,
    OUT_WRITES_BYTES(BytesToRead)
        PVOID                       Buffer,
    IN  QWORD                       BytesToRead,
    OUT QWORD*                      BytesRead
    );

// SyscallIdFileWrite
//******************************************************************************
// Function:     SyscallFileWrite
// Description:  Writes the content of Buffer into the FileHandle file.
// Returns:      STATUS
// Parameter:    IN UM_HANDLE FileHandle
// Parameter:    IN_READS_BYTES(BytesToWrite) PVOID Buffer
// Parameter:    IN QWORD BytesToWrite
// Parameter:    OUT QWORD* BytesWritten
//******************************************************************************
STATUS
SyscallFileWrite(
    IN  UM_HANDLE                   FileHandle,
    IN_READS_BYTES(BytesToWrite)
        PVOID                       Buffer,
    IN  QWORD                       BytesToWrite,
    OUT QWORD*                      BytesWritten
    );
// SyscallIdMemset
//******************************************************************************
// Function:     SyscallMemset
// Description:  Fills the memory region at Address with ValueToWrite for
//               BytesToWrite bytes. Validates that the address is within
//               user-mode address space and is writable.
// Returns:      STATUS - STATUS_SUCCESS if successful
//               STATUS_INVALID_PARAMETER if Address is NULL or invalid
//               STATUS_INVALID_PARAMETER if pointer validation fails
// Parameter:    OUT_WRITES(BytesToWrite) PBYTE Address - target memory address
// Parameter:    IN DWORD BytesToWrite - number of bytes to fill
// Parameter:    IN BYTE ValueToWrite - byte value to fill with
//******************************************************************************
STATUS
SyscallMemset(
    OUT_WRITES(BytesToWrite)        PBYTE Address,
    IN                              DWORD BytesToWrite,
    IN                              BYTE  ValueToWrite
    );

// SyscallIdDisableSyscalls
//******************************************************************************
// Function:     SyscallDisableSyscalls
// Description:  Disables or enables all system calls. When disabled, all system
//               calls except SyscallDisableSyscalls itself will fail with
//               STATUS_UNSUPPORTED. When enabled, system calls work normally.
// Returns:      STATUS - always STATUS_SUCCESS
// Parameter:    IN BOOLEAN Disable - TRUE to disable all other syscalls,
//               FALSE to enable them
//******************************************************************************
STATUS
SyscallDisableSyscalls(
    IN          BOOLEAN     Disable
    );

// SyscallIdSetGlobalVariable
//******************************************************************************
// Function:     SyscallSetGlobalVariable
// Description:  Sets a global variable accessible to all processes. If a
//               variable with the same name already exists, its value is
//               updated. Variable names are case-sensitive.
// Returns:      STATUS - STATUS_SUCCESS on success
//               STATUS_INVALID_PARAMETER if VariableName is NULL
//               STATUS_INVALID_PARAMETER if VarLength is 0
//               STATUS_HEAP_INSUFFICIENT_RESOURCES on memory allocation failure
// Parameter:    IN_READS_Z(VarLength) char* VariableName - name of the variable
// Parameter:    IN DWORD VarLength - length of variable name including null terminator
// Parameter:    IN QWORD Value - value to store
//******************************************************************************
STATUS
SyscallSetGlobalVariable(
    IN_READS_Z(VarLength)           char*   VariableName,
    IN                              DWORD   VarLength,
    IN                              QWORD   Value
    );

// SyscallIdGetGlobalVariable
//******************************************************************************
// Function:     SyscallGetGlobalVariable
// Description:  Gets the value of a global variable. Variable names are
//               case-sensitive. Returns STATUS_ELEMENT_NOT_FOUND if the variable
//               does not exist.
// Returns:      STATUS - STATUS_SUCCESS on success with value set
//               STATUS_INVALID_PARAMETER if VariableName is NULL
//               STATUS_INVALID_PARAMETER if VarLength is 0 or Value is NULL
//               STATUS_ELEMENT_NOT_FOUND if variable does not exist
// Parameter:    IN_READS_Z(VarLength) char* VariableName - name of the variable
// Parameter:    IN DWORD VarLength - length of variable name including null terminator
// Parameter:    OUT PQWORD Value - pointer to receive the value
//******************************************************************************
STATUS
SyscallGetGlobalVariable(
    IN_READS_Z(VarLength)           char*   VariableName,
    IN                              DWORD   VarLength,
    OUT                             PQWORD  Value
    );

// SyscallIdMutexInit
//******************************************************************************
// Function:     SyscallMutexInit
// Description:  Initializes a new mutex synchronization primitive. The mutex
//               is allocated from kernel pool and a user-mode handle (pointer)
//               is returned. The caller is responsible for freeing the mutex
//               using SyscallMutexDestroy.
// Returns:      STATUS - STATUS_SUCCESS if mutex initialized successfully
//               STATUS_INVALID_PARAMETER if Mutex pointer is NULL
//               STATUS_HEAP_INSUFFICIENT_RESOURCES if cannot allocate mutex
// Parameter:    OUT UM_HANDLE* Mutex - pointer to receive the mutex handle
//******************************************************************************
STATUS
SyscallMutexInit(
    OUT         UM_HANDLE*          Mutex
    );

// SyscallIdMutexAcquire
//******************************************************************************
// Function:     SyscallMutexAcquire
// Description:  Acquires ownership of a mutex. If the mutex is already owned
//               by another thread, the caller will block until the mutex is
//               released. A single thread can acquire the same mutex multiple
//               times (recursive acquisition).
// Returns:      STATUS - STATUS_SUCCESS if mutex acquired successfully
//               STATUS_INVALID_PARAMETER if Mutex handle is invalid
// Parameter:    IN UM_HANDLE Mutex - handle to the mutex to acquire
//******************************************************************************
STATUS
SyscallMutexAcquire(
    IN       UM_HANDLE          Mutex
    );

// SyscallIdMutexRelease
//******************************************************************************
// Function:     SyscallMutexRelease
// Description:  Releases ownership of a mutex previously acquired via
//               SyscallMutexAcquire. For recursive mutexes, the acquisition
//               count is decremented and the mutex is only fully released
//               when the count reaches zero.
// Returns:      STATUS - STATUS_SUCCESS if mutex released successfully
//               STATUS_INVALID_PARAMETER if Mutex handle is invalid
// Parameter:    IN UM_HANDLE Mutex - handle to the mutex to release
//******************************************************************************
STATUS
SyscallMutexRelease(
    IN       UM_HANDLE          Mutex
    );

// SyscallIdMutexDestroy
//******************************************************************************
// Function:     SyscallMutexDestroy
// Description:  Destroys a mutex synchronization primitive and frees
//               associated kernel resources. The mutex must not be owned
//               by any thread at the time of destruction.
// Returns:      STATUS - STATUS_SUCCESS if mutex destroyed successfully
//               STATUS_INVALID_PARAMETER if Mutex handle is invalid
// Parameter:    IN UM_HANDLE Mutex - handle to the mutex to destroy
//******************************************************************************
STATUS
SyscallMutexDestroy(
    IN       UM_HANDLE          Mutex
    );

// SyscallIdSwapOut
//******************************************************************************
// Function:     SyscallSwapOut
// Description:  Swaps a page at the given virtual address out to the swap
//               partition and unmaps the virtual address. When a page fault
//               occurs for this address, the page will be brought back in
//               from the swap partition.
// Returns:      STATUS - STATUS_SUCCESS if page swapped out successfully
//               STATUS_INVALID_PARAMETER if VirtualAddress is NULL or invalid
// Parameter:    IN PVOID VirtualAddress - The virtual address to swap out
//******************************************************************************
STATUS
SyscallSwapOut(
    IN       PVOID          VirtualAddress
    );
// SyscallIdMapZeroPage
//******************************************************************************
// Function:     SyscallMapZeroPage
// Description:  Marks the first page (page zero) as valid for allocation. When
//               a page fault occurs on page zero, the OS will allocate a
//               physical frame, zero it, and map it transparently.
// Returns:      STATUS - STATUS_SUCCESS if operation succeeded
//******************************************************************************
STATUS
SyscallMapZeroPage(
    void
    );

// SyscallIdUnmapZeroPage
//******************************************************************************
// Function:     SyscallUnmapZeroPage
// Description:  Marks the first page (page zero) as invalid. When a page fault
//               occurs on page zero after this call, the OS will terminate the
//               process.
// Returns:      STATUS - STATUS_SUCCESS if operation succeeded
//******************************************************************************
STATUS
SyscallUnmapZeroPage(
    void
    );
