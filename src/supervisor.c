#include "signals.h"
#include "types.h"
#include "supervisor.h"
#include "process.h"
#include "parser.h"
#include "logger.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

bool should_stop(void)
{
    // terminate or not
    if (shutdown_req) 
    {
        shutdown_req = 0;
        return true;
    }
    
    return false;
}

bool create_processes(const cJSON *json_data, process *p, size_t *count)
{
    cJSON *processes = cJSON_GetObjectItemCaseSensitive(json_data, "processes");

    if (cJSON_IsArray(processes)) 
    {
        int total = cJSON_GetArraySize(processes);

        if (total < 0 || total > MAX_PROCESSES) 
        {
            log_write(ERROR, "number of processes exceeds limit\n");
            return false;
        }

        *count = 0;

        cJSON *json_process = NULL;

        cJSON_ArrayForEach(json_process, processes) 
        {
            // add process name
            cJSON *name = cJSON_GetObjectItemCaseSensitive(json_process, "name");
            if (cJSON_IsString(name) && (name->valuestring != NULL)) 
            {
                p[*count].name = strdup(name->valuestring);

                if(p[*count].name == NULL)
                {
                    log_write(ERROR, "strdup failed\n");

                    free(p[*count].argv);
                    p[*count].name = NULL;
                    return false;
                }
            }
            else
            {
                log_write(ERROR, "Process name must be of type stirng, check json config\n");
                
                return false;
            }

            // add process max restarts
            cJSON *max_restart = cJSON_GetObjectItemCaseSensitive(json_process, "max_restarts");
            if (cJSON_IsNumber(max_restart) && max_restart->valueint >= 0) 
            {
                p[*count].restart.max_restart = max_restart->valueint;
            }
            else
            {  
                log_write(ERROR, "max_restarts must be a positive integer, check json conifg\n");

                return false;
            }

            // add process arguments
            cJSON *argv = cJSON_GetObjectItemCaseSensitive(json_process, "argv");
            if(cJSON_IsArray(argv))
            {
                cJSON *arg = NULL;

                size_t size = cJSON_GetArraySize(argv);

                p[*count].argv = calloc((size + 1), sizeof(*p[*count].argv)); // size + 1 for null termination

                // check if calloc succeeded 
                if (p[*count].argv == NULL) 
                {
                    log_write(ERROR, "calloc allocation failed\n");
                    return false;
                }

                int j = 0;

                cJSON_ArrayForEach(arg, argv)
                {
                    if(!cJSON_IsString(arg) || arg->valuestring == NULL) 
                    {
                        log_write(ERROR, "All arguments in argv must be of type string, check json config\n");

                        for(int k = 0; k < j; k++)
                        {
                            free(p[*count].argv[k]);
                        }

                        free(p[*count].argv);
                        return false;
                    }

                    p[*count].argv[j] = strdup(arg->valuestring);

                    if(p[*count].argv[j] == NULL)
                    {
                        log_write(ERROR, "strdup failed\n");

                        // clean up argv
                        for(int k = 0; k < j; k++)
                        {
                            free(p[*count].argv[k]);
                        }

                        free(p[*count].argv);
                        p[*count].argv = NULL;

                        return false;
                    }

                    j++;
                }
                
                p[*count].argv_count = j;

            }
            else
            {
                log_write(ERROR, "A process must have and argv, check json config\n");
                return false;
            }

            // add process restart policy
            cJSON *restart_policy = cJSON_GetObjectItemCaseSensitive(json_process, "restart");
            if(cJSON_IsString(restart_policy) && (strcmp(restart_policy->valuestring,"") != 0))
            {
                if(strcmp(restart_policy->valuestring, "always") == 0)
                {
                    p[*count].restart.policy = RES_ALWAYS;
                }
                else if(strcmp(restart_policy->valuestring,"never") == 0)
                {
                    p[*count].restart.policy = RES_NEVER;
                }
                else if(strcmp(restart_policy->valuestring,"on failure") == 0)
                {
                    p[*count].restart.policy = RES_ON_FAILURE;
                }
                else if(strcmp(restart_policy->valuestring,"on success") == 0)
                {
                    p[*count].restart.policy = RES_ON_SUCCESS;
                }
                else
                {
                    log_write(ERROR, "restart policy type unidentifed , policy types are (case sensitve) : \nalways\nnever\non failure\non success\\n");
                    return false;
                } 
            }
            else
            {
                log_write(ERROR, "restart policy must be of type string, and not empty\n");
    
                return false;
            }

            // add process cooldown period
            cJSON *cooldown_period = cJSON_GetObjectItemCaseSensitive(json_process, "cooldown period");
            if(cJSON_IsNumber(cooldown_period) && (cooldown_period->valuedouble >= 0))
            {
                p[*count].cooldown_time = cooldown_period->valuedouble;
            }
            else
            {
                log_write(ERROR, "cooldown_period must be a positive double, check json conifg\n");
            
                return false;
            }

            (*count)++;
        }
        
    }
    else
    {
        log_write(ERROR, "Invalid json syntax\n");

        return false;
    }

    return true;
}

int sup_init(char* argv[], process *Processes)
{
    install_sigterm();

    const char *filename = argv[1];
    const char *log_file = argv[2];

    log_start(log_file); // start log

    pid_t pid = getpid();
    
    char line[64];
    snprintf(line, sizeof(line), "Supervisor pid is : %ld\n",(long)pid );
    log_write(INFO, line);

    cJSON *json_data = Parse_json(filename);

    if(json_data == NULL)
    {
        log_write(ERROR, "json parsing failed\n");
        return -1;
    }

    size_t p_size = 0;

    if(!create_processes(json_data, Processes, &p_size))
    {
        log_write(ERROR, "process creation failed");
        cJSON_Delete(json_data);
        exit_cleanup(Processes, p_size);
        return -1;
    }

    cJSON_Delete(json_data);

    return (int)p_size;
}

void exit_cleanup(process *p, int p_size)
{
    for(int i = 0; i < p_size; i++)
    {
        int j = 0;
        while(p[i].argv[j] != NULL)
        {
            free(p[i].argv[j]);
            j++;
        }

        free(p[i].argv);
        free(p[i].name);

        p[i].argv = NULL;
        p[i].name = NULL;

    }

    log_close();

}
