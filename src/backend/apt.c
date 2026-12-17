#include "hermes/backend.h"

#include <stdlib.h>
#include <string.h>

#define APT_GET   "/usr/bin/apt-get"
#define APT_CACHE "/usr/bin/apt-cache"
#define APT       "/usr/bin/apt"

/* ========================================
 * Execution plan management
 * ======================================== */

void hermes_execution_plan_destroy(
    HermesExecutionPlan *plan
)
{
    if (plan == NULL) {
        return;
    }

    for (size_t i = 0; i < plan->count; ++i) {
        HermesProcessSpec *step = &plan->steps[i];

        if (step->argv != NULL) {
            for (size_t j = 0; j < step->argc; ++j) {
                free(step->argv[j]);
            }

            free(step->argv);
        }
    }

    free(plan->steps);

    *plan = (HermesExecutionPlan){0};
}

static HermesError plan_allocate(
    HermesExecutionPlan *plan,
    size_t count
)
{
    plan->steps = calloc(count, sizeof(*plan->steps));

    if (plan->steps == NULL) {
        return HERMES_ERROR_MEMORY;
    }

    plan->count = count;

    return HERMES_OK;
}

/* ========================================
 * Process specification builder
 * ======================================== */

static HermesError build_step(
    HermesProcessSpec *step,
    const char *executable,
    const char *action,
    bool assume_yes,
    size_t operand_count,
    const char *const *operands
)
{
    const size_t argc =
        2 + (assume_yes ? 1 : 0) + operand_count;

    step->executable = executable;
    step->argc = argc;

    step->argv = calloc(argc + 1, sizeof(*step->argv));

    if (step->argv == NULL) {
        return HERMES_ERROR_MEMORY;
    }

    size_t index = 0;

    step->argv[index++] = strdup(executable);
    step->argv[index++] = strdup(action);

    if (assume_yes) {
        step->argv[index++] = strdup("-y");
    }

    for (size_t i = 0; i < operand_count; ++i) {
        step->argv[index++] = strdup(operands[i]);
    }

    for (size_t i = 0; i < argc; ++i) {
        if (step->argv[i] == NULL) {
            return HERMES_ERROR_MEMORY;
        }
    }

    step->argv[argc] = NULL;

    return HERMES_OK;
}

/* ========================================
 * Command validation
 * ======================================== */

static HermesError validate_command(
    const HermesCommand *command
)
{
    if (command == NULL) {
        return HERMES_ERROR_INVALID_ARG;
    }

    if (command->operand_count > 0 &&
        command->operands == NULL) {
        return HERMES_ERROR_INVALID_ARG;
    }

    for (size_t i = 0; i < command->operand_count; ++i) {
        const char *operand = command->operands[i];

        if (operand == NULL ||
            operand[0] == '\0' ||
            operand[0] == '-') {
            return HERMES_ERROR_INVALID_ARG;
        }
    }

    switch (command->type) {
        case HERMES_CMD_INSTALL:
        case HERMES_CMD_REMOVE:
        case HERMES_CMD_SEARCH:
        case HERMES_CMD_INFO:
            if (command->operand_count == 0) {
                return HERMES_ERROR_INVALID_ARG;
            }
            break;

        case HERMES_CMD_UPDATE:
        case HERMES_CMD_UPGRADE:
        case HERMES_CMD_CHECK_UPDATE:
        case HERMES_CMD_AUTOREMOVE:
            if (command->operand_count != 0) {
                return HERMES_ERROR_INVALID_ARG;
            }
            break;

        case HERMES_CMD_LIST:
            if (command->operand_count != 1 ||
                strcmp(command->operands[0], "installed") != 0) {
                return HERMES_ERROR_UNSUPPORTED;
            }
            break;

        case HERMES_CMD_CLEAN:
            if (command->operand_count != 1 ||
                strcmp(command->operands[0], "all") != 0) {
                return HERMES_ERROR_UNSUPPORTED;
            }
            break;

        default:
            return HERMES_ERROR_UNSUPPORTED;
    }

    if (command->assume_yes) {
        switch (command->type) {
            case HERMES_CMD_INSTALL:
            case HERMES_CMD_REMOVE:
            case HERMES_CMD_UPDATE:
            case HERMES_CMD_UPGRADE:
            case HERMES_CMD_AUTOREMOVE:
                break;

            default:
                return HERMES_ERROR_UNSUPPORTED;
        }
    }

    return HERMES_OK;
}

/* ========================================
 * Single-step execution plan
 * ======================================== */

static HermesError build_single_plan(
    HermesExecutionPlan *plan,
    const char *executable,
    const char *action,
    bool assume_yes,
    size_t operand_count,
    const char *const *operands
)
{
    HermesError error = plan_allocate(plan, 1);

    if (error != HERMES_OK) {
        return error;
    }

    return build_step(
        &plan->steps[0],
        executable,
        action,
        assume_yes,
        operand_count,
        operands
    );
}

/* ========================================
 * Update execution plan
 * ======================================== */

static HermesError build_update_plan(
    const HermesCommand *command,
    HermesExecutionPlan *plan
)
{
    HermesError error = plan_allocate(plan, 2);

    if (error != HERMES_OK) {
        return error;
    }

    error = build_step(
        &plan->steps[0],
        APT_GET,
        "update",
        false,
        0,
        NULL
    );

    if (error != HERMES_OK) {
        return error;
    }

    return build_step(
        &plan->steps[1],
        APT_GET,
        "upgrade",
        command->assume_yes,
        0,
        NULL
    );
}

/* ========================================
 * Check-update execution plan
 * ======================================== */

static HermesError build_check_update_plan(
    HermesExecutionPlan *plan
)
{
    HermesError error = plan_allocate(plan, 2);

    if (error != HERMES_OK) {
        return error;
    }

    error = build_step(
        &plan->steps[0],
        APT_GET,
        "update",
        false,
        0,
        NULL
    );

    if (error != HERMES_OK) {
        return error;
    }

    const char *operands[] = {
        "--upgradable"
    };

    return build_step(
        &plan->steps[1],
        APT,
        "list",
        false,
        1,
        operands
    );
}

/* ========================================
 * APT command translation
 * ======================================== */

static HermesError apt_build_plan(
    const HermesCommand *command,
    HermesExecutionPlan *plan
)
{
    if (plan == NULL) {
        return HERMES_ERROR_INVALID_ARG;
    }

    *plan = (HermesExecutionPlan){0};

    HermesError error = validate_command(command);

    if (error != HERMES_OK) {
        return error;
    }

    switch (command->type) {
        case HERMES_CMD_INSTALL:
            error = build_single_plan(
                plan, APT_GET, "install",
                command->assume_yes,
                command->operand_count,
                command->operands
            );
            break;

        case HERMES_CMD_REMOVE:
            error = build_single_plan(
                plan, APT_GET, "remove",
                command->assume_yes,
                command->operand_count,
                command->operands
            );
            break;

        case HERMES_CMD_UPDATE:
        case HERMES_CMD_UPGRADE:
            error = build_update_plan(command, plan);
            break;

        case HERMES_CMD_SEARCH:
            error = build_single_plan(
                plan, APT_CACHE, "search",
                false,
                command->operand_count,
                command->operands
            );
            break;

        case HERMES_CMD_INFO:
            error = build_single_plan(
                plan, APT_CACHE, "show",
                false,
                command->operand_count,
                command->operands
            );
            break;

        case HERMES_CMD_LIST: {
            const char *operands[] = {
                "--installed"
            };

            error = build_single_plan(
                plan, APT, "list",
                false, 1, operands
            );
            break;
        }

        case HERMES_CMD_CHECK_UPDATE:
            error = build_check_update_plan(plan);
            break;

        case HERMES_CMD_AUTOREMOVE:
            error = build_single_plan(
                plan, APT_GET, "autoremove",
                command->assume_yes,
                0, NULL
            );
            break;

        case HERMES_CMD_CLEAN:
            error = build_single_plan(
                plan, APT_GET, "clean",
                false, 0, NULL
            );
            break;

        default:
            error = HERMES_ERROR_UNSUPPORTED;
            break;
    }

    if (error != HERMES_OK) {
        hermes_execution_plan_destroy(plan);
    }

    return error;
}

/* ========================================
 * Backend registration
 * ======================================== */

static const HermesBackend APT_BACKEND = {
    .type = HERMES_BACKEND_APT,
    .name = "APT",
    .build_plan = apt_build_plan
};

const HermesBackend *hermes_backend_apt(void)
{
    return &APT_BACKEND;
}