#pragma once

typedef enum _SYSCALL_ID
{
    SyscallIdIdentifyVersion,

    // Thread Management
    SyscallIdThreadExit,
    SyscallIdThreadCreate,
    SyscallIdThreadGetTid,
    SyscallIdThreadWaitForTermination,
    SyscallIdThreadCloseHandle,

    // Process Management
    SyscallIdProcessExit,
    SyscallIdProcessCreate,
    SyscallIdProcessGetPid,
    SyscallIdProcessWaitForTermination,
    SyscallIdProcessCloseHandle,

    // Memory management 
    SyscallIdVirtualAlloc,
    SyscallIdVirtualFree,

    // File management
    SyscallIdFileCreate,
    SyscallIdFileClose,
    SyscallIdFileRead,
    SyscallIdFileWrite,

    // Memory operations
    SyscallIdMemset,

    // System control
    SyscallIdDisableSyscalls,

    // Global variables (inter-process communication)
    SyscallIdSetGlobalVariable,
    SyscallIdGetGlobalVariable,

    // Synchronization primitives
    SyscallIdMutexInit,
    SyscallIdMutexAcquire,
    SyscallIdMutexRelease,
    SyscallIdMutexDestroy,

    // Memory swapping
    SyscallIdSwapOut,

    // Page zero mapping control
    SyscallIdMapZeroPage,
    SyscallIdUnmapZeroPage,

    SyscallIdReserved = SyscallIdUnmapZeroPage + 1
} SYSCALL_ID;
