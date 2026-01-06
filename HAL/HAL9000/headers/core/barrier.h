#pragma once

#include "cal_types.h"

typedef struct _BARRIER
{
    DWORD NoOfParticipants;
    volatile DWORD Counter;
    volatile DWORD Sense;
} BARRIER, *PBARRIER;

void BarrierInit(
    PBARRIER        Barrier,
    DWORD           NoOfParticipants
    );

void BarrierWait(
    PBARRIER        Barrier
    );
