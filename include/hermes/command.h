#ifndef HERMES_COMMAND_H
#define HERMES_COMMAND_H

#include <stdbool.h>
#include <stddef.h>

#include "hermes/error.h"

typedef enum {
    HERMES_CMD_UNKNOWN = 0,
    HERMES_CMD_HELP,
    HERMES_CMD_VERSION,
    HERMES_CMD_INSTALL,
    HERMES_CMD_REMOVE,
    HERMES_CMD_UPDATE,
    HERMES_CMD_UPGRADE,
    HERMES_CMD_SEARCH,
    HERMES_CMD_INFO,
    HERMES_CMD_LIST,
    HERMES_CMD_CHECK_UPDATE,
    HERMES_CMD_AUTOREMOVE,
    HERMES_CMD_CLEAN
} HermesCommandType;

typedef struct {
    HermesCommandType type;

    bool assume_yes;
    bool dry_run;
    bool verbose;

    size_t operand_count;
    const char **operands;
} HermesCommand;

HermesError hermes_command_parse(
    int argc,
    char *const argv[],
    HermesCommand *command
);

void hermes_command_destroy(
    HermesCommand *command
);

const char *hermes_command_name(
    HermesCommandType type
);

#endif /* HERMES_COMMAND_H */