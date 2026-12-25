#define _GNU_SOURCE

#include "process.h"
#include "signals.h"
#include "supervisor.h"
#include "types.h"
#include "logger.h"

#include <signal.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void process_start(process* p, sigset_t set)
{
    fflush(stdout);

    pid_t pid = fork();

    if(pid == -1)
    {
        log_write(ERROR, "fork failed\n");
    }
    else if(pid == 0) // child code
    {
        restore_signal_handling(set);
        
        execvp(p->argv[0], p->argv);

        char line[256];
        char *error = strerror(errno);
        snprintf(line, sizeof(line), "execvp : %s\n", error);

        log_write(ERROR, line);

        _exit(1);
    }
    else // parent code 
    {
        char line[128];
        snprintf(line, sizeof(line), "started %s with pid : %d\n", p->name, pid);

        log_write(INFO, line);
        p->pid = pid;
        p->is_running = true;
    }
}

void supervisor_handle_status(int status, process *p)
{
    char line[128];

    if (WIFEXITED(status)) 
    {
        snprintf(line, sizeof(line), "%s [%d] exited normally with status: %d\n",p->name ,p->pid, WEXITSTATUS(status));
        log_write(INFO, line);

        p->status.exit_code = WEXITSTATUS(status);
    } 
    else if (WIFSIGNALED(status)) 
    {
        snprintf(line, sizeof(line), "%s [%d] terminated by signal: %d\n",p->name ,p->pid,WTERMSIG(status));
        log_write(INFO, line);

        p->status.term_signal = WTERMSIG(status);
        p->status.exit_code = 128 + p->status.term_signal;

        if (WCOREDUMP(status)) 
        {
            snprintf(line, sizeof(line), "%s [%d] dumped core.\n", p->name, p->pid);
            log_write(INFO , line);
            
            p->status.core_dumped = true;
        }
    } 
    else if (WIFSTOPPED(status)) 
    {
        snprintf(line, sizeof(line), "%s [%d] was stopped by signal: %d\n", p->name ,p->pid,WSTOPSIG(status));
        log_write(INFO, line);
        
        p->status.stop_signal = WSTOPSIG(status);
        p->status.exit_code = 128 + p->status.stop_signal;

    } 
    else if (WIFCONTINUED(status)) 
    {
        snprintf(line, sizeof(line), "%s [%d] resumed execution.\n",p->name, p->pid);
        log_write(INFO , line);
    }
}

process* find_process(process *Processes, pid_t pid, int p_size)
{
    for(int i = 0; i < p_size; i++)
    {
        if(Processes[i].pid == pid)
        {
            return &Processes[i];
        }
    }

    return NULL;
}

void handle_restart(process *p, sigset_t set)
{
    char line[128];

    if(p->restart.policy == RES_ALWAYS)
    {
        if(p->restart.restart_count < p->restart.max_restart)
        {    
            p->restart.restart_count++;
            p->restart.restart_pending = false;

            process_start(p,set);
        }
        else 
        {
            snprintf(line, sizeof(line), "%d exceeded restart limit\n", p->pid);

            log_write(INFO, line);
        }
    }
    else if(p->restart.policy == RES_ON_SUCCESS)
    {
        if(p->status.exit_code == 0)
        {
            if(p->restart.restart_count < p->restart.max_restart)
            {    
                p->restart.restart_count++;
                p->restart.restart_pending = false;

                process_start(p,set);
            }
            else 
            {
                snprintf(line, sizeof(line), "%d exceeded restart limit\n", p->pid);
                log_write(INFO, line);
            }
        }
    }
    else if(p->restart.policy == RES_ON_FAILURE)
    {
        if(p->status.exit_code != 0)
        {
            if(p->restart.restart_count < p->restart.max_restart)
            {    
                p->restart.restart_count++;
                p->restart.restart_pending = false;           
                
                process_start(p,set);
            }
            else 
            {
                snprintf(line, sizeof(line), "%d exceeded restart limit\n", p->pid);
                log_write(INFO, line);
            }
        }
    }
}

void kill_all_children(process *Processes, int p_size)
{
    for(int i = 0; i < p_size; i++)
    {
        process* p = &Processes[i];

        if(p->is_running)
        {
            char line[128];

            snprintf(line, sizeof(line), "killing pid : %d\n", p->pid);
            log_write(INFO, line);
            
            kill(p->pid, SIGTERM);
        }
    }   
}

void handle_cooldown_p(process *p, sigset_t set)
{
    if(p->restart.restart_count < p->restart.max_restart)
    {
        if(p->cooldown_left <= 0)
        {
            handle_restart(p, set);
        }
        else
        {
            p->cooldown_left -= 0.1;
        }
    }
}

bool should_wait_stop(process *Processes, int p_size)
{
    for(int i = 0; i < p_size; i++)
    {
        process *p = &Processes[i];

        if(p->is_running == true || p->restart.restart_pending == true)
        {
            return false;
        }
        
    }
    return true;
}

void should_process_restart(process *p)
{
    bool count = (p->restart.restart_count < p->restart.max_restart);

    if(p->restart.policy == RES_ALWAYS && count)
    {
        p->cooldown_left = p->cooldown_time;
        p->restart.restart_pending = true;
    }
    else if(p->restart.policy == RES_NEVER)
    {
        p->restart.restart_pending = false;
    }
    else if(p->restart.policy == RES_ON_SUCCESS)
    {
        if(p->status.exit_code == 0 && count)
        {
            p->cooldown_left = p->cooldown_time;
            p->restart.restart_pending = true;
        }
    }
    else if(p->restart.policy == RES_ON_FAILURE)
    {
        if(p->status.exit_code != 0 && count)
        {
            p->cooldown_left = p->cooldown_time;
            p->restart.restart_pending = true;
        }
    }
}

void process_wait(process* Processes, int p_size, sigset_t set)
{
    bool should_loop_stop = false;

    struct timespec *timeout;
    timeout = malloc(sizeof(struct timespec));
    timeout->tv_sec = 0;
    timeout->tv_nsec = 100000000;

    siginfo_t info;

    while(!should_loop_stop)
    {
        int sig = sigtimedwait(&set, &info, timeout);

        if(sig == SIGCHLD)
        {
            int child_status;
            pid_t pid;

            while((pid = waitpid(-1, &child_status, WNOHANG)) > 0)
            {
                //schedule next resart based on restart policy

                process* p = find_process(Processes ,pid, p_size);

                if(p != NULL)
                {
                    supervisor_handle_status(child_status, p);
                    should_process_restart(p);
                    p->is_running = false;
                }
            }
        }
        else
        {
            if(errno == EAGAIN)
            {
                // check if some process have exceeded their cooldown period and restart them if necessary
                // handle cooldown for all processes
                
                for(int i = 0; i < p_size; i++)
                {
                    process* p = &Processes[i];
                    
                    if(!p->is_running && p->restart.restart_pending)
                    {
                        handle_cooldown_p(p, set);
                    }
                }
            }
            if(errno == EINTR)
            {   
                log_write(INFO, "Waitpid interrupted\n");
            }
        }

        if(should_stop())
        {
            log_write(INFO, "Supervisor is interrupted by SIGTERM, shutting down\n");

            kill_all_children(Processes, p_size);

            while(waitpid(-1, NULL, 0) > 0); // reap children so they dont become zombie processes
            
            for(int i = 0; i < p_size; i++)
            {
                Processes[i].is_running = false;
                Processes[i].restart.restart_pending = false;
            }
        }

        should_loop_stop = should_wait_stop(Processes, p_size);
    }   
}


