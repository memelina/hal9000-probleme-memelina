#pragma once

#include "cal_annotate.h"

void
(CDECL CmdCalculateSum)(
    IN      QWORD       NumberOfParameters,
    IN_Z    char*       NumberOfThreadsString,
    IN_Z    char*       FilePath
    );
void
(CDECL CmdCalculateSumShared)(
    IN      QWORD       NumberOfParameters,
    IN_Z    char*       NumberOfThreadsString,
    IN_Z    char*       FilePath
    );