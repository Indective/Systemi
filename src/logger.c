#include "logger.h"

#include <time.h>
#include <unistd.h>

void log_start(char *filename_)
{
    filename = filename_;

    if(!filename)
    {
        printf("filename cannot be null\n");
        _exit(1);
    }

    file = fopen(filename, "w");

    if(!file)
    {
        printf("cannot open file\n");
        _exit(1);
    }
}

void log_write(const log_type log_type, const char *line)
{
    char *log_string;
    switch (log_type)
    {
        case DEBUG:    log_string = "DEBUG"; break;
        case INFO:     log_string = "INFO"; break;
        case WARNING:  log_string = "WARNING"; break;
        case ERROR:    log_string = "ERROR"; break;
        default:       log_string = "UNKOWN"; break;
    }


    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char time_text[9]; // "HH:MM:SS" plus the terminating '\0'

    if (local != NULL && strftime(time_text, sizeof(time_text), "%H:%M:%S", local) > 0) 
    {
        fprintf(file, "[%s] %s : %s", time_text,log_string, line);        
    }
    else
    {
        fprintf(file, "%s : %s",log_string, line);
    }
}

void log_close()
{
    if(file)
    {
        fclose(file);
        file = NULL;
    }
}

void log_basics(int p_size, process *Processes)
{
    // print the basics at the start of the session

    fputc('\n', file);
    // process(es)
    for(int i = 0; i < p_size; i++)
    {
        process* p = &Processes[i];
        

        fputs("INFO : processes : \n", file);
        fprintf(file ,"INFO : process name : %s\n", p->name);
        fprintf(file ,"INFO : max restarts : %d\n", p->restart.max_restart);
        fprintf(file ,"INFO : cooldown time : %f\n", p->cooldown_time);
        fprintf(file, "INFO : pid : %d\n", p->pid);

        for(int j = 0; j < p->argv_count; j++)
        {
            fprintf(file, "INFO : argv[%d] : %s\n", j, p->argv[j]);
        }
    }

}


