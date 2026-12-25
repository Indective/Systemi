#include <cJSON.h>

#include "signals.h"
#include "process.h"
#include "types.h"
#include "supervisor.h"
#include "logger.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

// to do : 
// Add restart limits and backoff done
// handle supervisor exit cleanup done
// add cooldown period for restart done

/* add logging : 
* make logger.h , logger.c
* for each time the program runs, the new log is added to the very bottom of the current (log.txt)
* log.txt should include the following at the top of every logging session : date, time, process'es' properties.
* functions : log_write, log_init, log_close.
* log_write and log_close are pretty self explanotary, log_close should just write a few empty lines towards the bottom of log.txt in order to make text actually readable
* log_write, have a couple modes : debug, warning, error, unknown, info.
* mostly will be used during supervisor init and process creation and lifecycle
*/


int main(int argc, char* argv[])
{
    if(argc != 3)
    {
        printf("Wrong argv format, correct format is : [./systemi] [json config] [log file name]\n");
        _exit(1);
    }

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

    log_basics(p_size, Processes);

    process_wait(Processes, p_size, set);

    sigprocmask(SIG_UNBLOCK, &set, NULL);

    exit_cleanup(Processes, p_size);

    return 0;
}

