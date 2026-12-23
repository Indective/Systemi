#include <cJSON.h>

#include "signals.h"
#include "process.h"
#include "types.h"
#include "supervisor.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

// to do : 
// Add restart limits and backoff
// handle supervisor exit cleanup 
// add cooldown period for restart
// add logging


int main(int argc, char* argv[])
{
    process Processes[MAX_PROCESSES] = {0};

    int p_size = sup_init(argv, Processes);

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGCHLD);

    sigprocmask(SIG_BLOCK, &set, NULL);

    for(int i = 0; i < p_size; i++)
    {
        process_start(&Processes[i], set);
    }

    process_wait(Processes, p_size, set);

    sigprocmask(SIG_UNBLOCK, &set, NULL);

    exit_cleanup(Processes, p_size);

    return 0;
}

