#pragma once

#include "types.h"

#include <stdio.h>
#include <unistd.h>

static char *filename;
static FILE *file = NULL;

void log_start(char *filename_);

void log_write(const log_type log_type, const char *line);

void log_close();

void log_basics(int p_size, process *Processes); 

char* get_time();