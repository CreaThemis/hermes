#ifndef HERMES_ERROR_H
#define HERMES_ERROR_H

typedef enum {
    HERMES_OK                   = 0,
    HERMES_ERROR_GENERAL        = 1,
    HERMES_ERROR_INVALID_ARG    = 2,
    HERMES_ERROR_UNSUPPORTED    = 3,
    HERMES_ERROR_BACKEND        = 4,
    HERMES_ERROR_PROCESS        = 5,
    HERMES_ERROR_MEMORY         = 6,
    HERMES_ERROR_PERMISSION     = 7
} HermesError;

#endif /* HERMES_ERROR_H */