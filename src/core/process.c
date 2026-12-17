//
// Created by yunay on 2026/12/17.
//

#include "hermes/process.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

/* ========================================
 * Process specification validation
 * ======================================== */

static HermesError validate_process_spec(
    const HermesProcessSpec *spec)
{
    if (spec == NULL ||
        spec->executable == NULL ||
        spec->executable[0] != '/' ||
        spec->argv == NULL ||
        spec->argc == 0)
    {
        return HERMES_ERROR_INVALID_ARG;
    }

    for (size_t i = 0; i < spec->argc; ++i)
    {
        if (spec->argv[i] == NULL)
        {
            return HERMES_ERROR_INVALID_ARG;
        }
    }

    if (spec->argv[spec->argc] != NULL)
    {
        return HERMES_ERROR_INVALID_ARG;
    }

    return HERMES_OK;
}

/* ========================================
 * Process display
 * ======================================== */

static void print_argument(const char *argument)
{
    putchar('\'');

    for (const char *p = argument; *p != '\0'; ++p)
    {
        if (*p == '\'')
        {
            fputs("'\\''", stdout);
        }
        else
        {
            putchar(*p);
        }
    }

    putchar('\'');
}

void hermes_process_print(
    const HermesProcessSpec *spec)
{
    if (validate_process_spec(spec) != HERMES_OK)
    {
        return;
    }

    print_argument(spec->executable);

    for (size_t i = 1; i < spec->argc; ++i)
    {
        putchar(' ');
        print_argument(spec->argv[i]);
    }

    putchar('\n');
}

/* ========================================
 * Process execution
 * ======================================== */

HermesError hermes_process_execute(
    const HermesProcessSpec *spec,
    HermesProcessResult *result)
{
    if (result == NULL)
    {
        return HERMES_ERROR_INVALID_ARG;
    }

    *result = (HermesProcessResult){0};

    HermesError error = validate_process_spec(spec);

    if (error != HERMES_OK)
    {
        return error;
    }

    /*
     * Flush buffered output before creating
     * the child process.
     */
    fflush(NULL);

    const pid_t pid = fork();

    if (pid < 0)
    {
        perror("[Hermes] fork");
        return HERMES_ERROR_PROCESS;
    }

    /* Child process */
    if (pid == 0)
    {
        execv(spec->executable, spec->argv);

        /*
         * execv() returns only when execution fails.
         */
        const int exec_error = errno;

        static const char message[] =
            "[Hermes] Failed to execute backend.\n";

        (void)write(
            STDERR_FILENO,
            message,
            sizeof(message) - 1);

        _exit(exec_error == ENOENT ? 127 : 126);
    }

    /* Parent process */
    int status = 0;
    pid_t waited;

    do
    {
        waited = waitpid(pid, &status, 0);
    } while (waited < 0 && errno == EINTR);

    if (waited < 0)
    {
        perror("[Hermes] waitpid");
        return HERMES_ERROR_PROCESS;
    }

    if (WIFEXITED(status))
    {
        result->exited = true;
        result->exit_code = WEXITSTATUS(status);

        return HERMES_OK;
    }

    if (WIFSIGNALED(status))
    {
        result->signaled = true;
        result->signal_number = WTERMSIG(status);

        return HERMES_OK;
    }

    return HERMES_ERROR_PROCESS;
}

/* ========================================
 * Execution plan validation
 * ======================================== */

static HermesError validate_execution_plan(
    const HermesExecutionPlan *plan)
{
    if (plan == NULL ||
        plan->count == 0 ||
        plan->steps == NULL)
    {
        return HERMES_ERROR_INVALID_ARG;
    }

    for (size_t i = 0; i < plan->count; ++i)
    {
        HermesError error =
            validate_process_spec(&plan->steps[i]);

        if (error != HERMES_OK)
        {
            return error;
        }
    }

    return HERMES_OK;
}

/* ========================================
 * Execution plan runner
 * ======================================== */

HermesError hermes_execution_plan_execute(
    const HermesExecutionPlan *plan,
    bool dry_run,
    bool verbose,
    HermesProcessResult *result)
{
    if (result == NULL)
    {
        return HERMES_ERROR_INVALID_ARG;
    }

    *result = (HermesProcessResult){0};

    HermesError error = validate_execution_plan(plan);

    if (error != HERMES_OK)
    {
        return error;
    }

    if (dry_run || verbose)
    {
        printf(
            "[Hermes] Execution plan: %zu step(s)\n",
            plan->count);
    }

    for (size_t i = 0; i < plan->count; ++i)
    {
        const HermesProcessSpec *step =
            &plan->steps[i];

        if (dry_run || verbose)
        {
            printf(
                "[%zu/%zu] ",
                i + 1,
                plan->count);

            hermes_process_print(step);
            fflush(stdout);
        }

        if (dry_run)
        {
            continue;
        }

        error = hermes_process_execute(
            step,
            result);

        if (error != HERMES_OK)
        {
            return error;
        }

        if (result->signaled)
        {
            fprintf(
                stderr,
                "[Hermes] Step %zu terminated by signal %d.\n",
                i + 1,
                result->signal_number);

            return HERMES_OK;
        }

        if (!result->exited)
        {
            return HERMES_ERROR_PROCESS;
        }

        if (result->exit_code != 0)
        {
            fprintf(
                stderr,
                "[Hermes] Step %zu failed with exit code %d.\n",
                i + 1,
                result->exit_code);

            return HERMES_OK;
        }
    }

    if (dry_run)
    {
        result->exited = true;
        result->exit_code = 0;

        puts("[Hermes] Dry run completed.");
    }

    return HERMES_OK;
}