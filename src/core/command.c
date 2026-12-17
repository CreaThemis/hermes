#include "hermes/command.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    HermesCommandType type;
} CommandEntry;

static const CommandEntry COMMAND_TABLE[] = {
    {"help",         HERMES_CMD_HELP},
    {"version",      HERMES_CMD_VERSION},
    {"install",      HERMES_CMD_INSTALL},
    {"remove",       HERMES_CMD_REMOVE},
    {"update",       HERMES_CMD_UPDATE},
    {"upgrade",      HERMES_CMD_UPGRADE},
    {"search",       HERMES_CMD_SEARCH},
    {"info",         HERMES_CMD_INFO},
    {"list",         HERMES_CMD_LIST},
    {"check-update", HERMES_CMD_CHECK_UPDATE},
    {"autoremove",   HERMES_CMD_AUTOREMOVE},
    {"clean",        HERMES_CMD_CLEAN}
};

#define COMMAND_COUNT \
    (sizeof(COMMAND_TABLE) / sizeof(COMMAND_TABLE[0]))

static HermesCommandType find_command(const char *name)
{
    for (size_t i = 0; i < COMMAND_COUNT; ++i) {
        if (strcmp(name, COMMAND_TABLE[i].name) == 0) {
            return COMMAND_TABLE[i].type;
        }
    }

    return HERMES_CMD_UNKNOWN;
}

const char *hermes_command_name(HermesCommandType type)
{
    for (size_t i = 0; i < COMMAND_COUNT; ++i) {
        if (COMMAND_TABLE[i].type == type) {
            return COMMAND_TABLE[i].name;
        }
    }

    return "unknown";
}

void hermes_command_destroy(HermesCommand *command)
{
    if (command == NULL) {
        return;
    }

    free(command->operands);
    *command = (HermesCommand){0};
}

HermesError hermes_command_parse(
    int argc,
    char *const argv[],
    HermesCommand *command
)
{
    if (command == NULL) {
        return HERMES_ERROR_INVALID_ARG;
    }

    *command = (HermesCommand){0};

    if (argc < 1 || argv == NULL) {
        return HERMES_ERROR_INVALID_ARG;
    }

    if (argc == 1) {
        command->type = HERMES_CMD_HELP;
        return HERMES_OK;
    }

    command->operands = calloc(
        (size_t)argc,
        sizeof(*command->operands)
    );

    if (command->operands == NULL) {
        return HERMES_ERROR_MEMORY;
    }

    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];

        if (strcmp(arg, "-y") == 0 ||
            strcmp(arg, "--assumeyes") == 0) {
            command->assume_yes = true;
            continue;
        }

        if (strcmp(arg, "--dry-run") == 0) {
            command->dry_run = true;
            continue;
        }

        if (strcmp(arg, "-v") == 0 ||
            strcmp(arg, "--verbose") == 0) {
            command->verbose = true;
            continue;
        }

        if (strcmp(arg, "-h") == 0 ||
            strcmp(arg, "--help") == 0) {
            command->type = HERMES_CMD_HELP;
            return HERMES_OK;
        }

        if (strcmp(arg, "--version") == 0) {
            command->type = HERMES_CMD_VERSION;
            return HERMES_OK;
        }

        if (arg[0] == '-') {
            hermes_command_destroy(command);
            return HERMES_ERROR_UNSUPPORTED;
        }

        if (command->type == HERMES_CMD_UNKNOWN) {
            command->type = find_command(arg);

            if (command->type == HERMES_CMD_UNKNOWN) {
                hermes_command_destroy(command);
                return HERMES_ERROR_UNSUPPORTED;
            }

            continue;
        }

        command->operands[command->operand_count++] = arg;
    }

    if (command->type == HERMES_CMD_UNKNOWN) {
        hermes_command_destroy(command);
        return HERMES_ERROR_INVALID_ARG;
    }

    return HERMES_OK;
}