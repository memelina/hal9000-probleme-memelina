#include "barrier.h"
#include "cal_atomic.h"

void BarrierInit(
    PBARRIER Barrier,
    DWORD NoOfParticipants
    )
{
    Barrier->NoOfParticipants = NoOfParticipants;
    Barrier->Counter = 0;
    Barrier->Sense = 0;
}

void BarrierWait(
    PBARRIER Barrier
    )
{
    DWORD sense = Barrier->Sense;
    DWORD count = AtomicIncrement32(&Barrier->Counter);
    if (count == Barrier->NoOfParticipants)
    {
        Barrier->Counter = 0;
        Barrier->Sense = !sense;
    }
    else
    {
        while (Barrier->Sense == sense)
        {
            // busy-wait
        }
    }
}
