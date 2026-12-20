#include <cJSON.h>

#include "signals.h"
#include "process.h"
#include "types.h"
#include "supervisor.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

// 1. Implement restart policies properly
// 2. rename policies enum   done 
// 3. Add restart limits and backoff
// 5. Add configuration    pretty much done

// handle supervisor exit cleanup 


int main(int argc, char* argv[])
{
    process Processes[MAX_PROCESSES] = {0};

    int p_size = sup_init(argv, Processes);

    printf("argc  : %d\n", argc); // satisfy compiler error

    for(int i = 0; i < p_size; i++)
    {
        process_start(&Processes[i]);
    }

    process_wait(Processes, p_size);

    exit_cleanup(Processes, p_size);

    return 0;
}

