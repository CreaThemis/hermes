#ifndef HERMES_PROCESS_H
#define HERMES_PROCESS_H

#include <stdbool.h>

#include "backend.h"
#include "error.h"

typedef struct {
    bool exited;
    bool signaled;

    int exit_code;
    int signal_number;
} HermesProcessResult;

HermesError hermes_process_execute(
    const HermesProcessSpec *spec,
    HermesProcessResult *result
);

HermesError hermes_execution_plan_execute(
    const HermesExecutionPlan *plan,
    bool dry_run,
    bool verbose,
    HermesProcessResult *result
);

void hermes_process_print(
    const HermesProcessSpec *spec
);

#endif /* HERMES_PROCESS_H */