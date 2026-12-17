#ifndef HERMES_BACKEND_H
#define HERMES_BACKEND_H

#include <stddef.h>

#include "hermes/command.h"
#include "hermes/error.h"

typedef enum {
    HERMES_BACKEND_UNKNOWN = 0,
    HERMES_BACKEND_APT,
    HERMES_BACKEND_DNF,
    HERMES_BACKEND_YUM,
    HERMES_BACKEND_PACMAN,
    HERMES_BACKEND_ZYPPER
} HermesBackendType;

typedef struct {
    const char *executable;
    size_t argc;
    char **argv;
} HermesProcessSpec;

typedef struct {
    size_t count;
    HermesProcessSpec *steps;
} HermesExecutionPlan;

typedef struct {
    HermesBackendType type;
    const char *name;

    HermesError (*build_plan)(
        const HermesCommand *command,
        HermesExecutionPlan *plan
    );
} HermesBackend;

const HermesBackend *hermes_backend_apt(void);

void hermes_execution_plan_destroy(
    HermesExecutionPlan *plan
);

#endif /* HERMES_BACKEND_H */