#pragma once

#include "types.h"
#include <stdio.h>
#include <stdlib.h>

void process_start(process* p, sigset_t set);

void process_wait(process* Processes , int p_size, sigset_t set);

void supervisor_handle_status(int status, process *p);

process* find_process(process* Processes, pid_t pid, int p_size);

void handle_restart(process* p, sigset_t set);

void kill_all_children(process* Processes, int p_size);

void handle_cooldown_p(process* p, sigset_t set);

bool should_wait_stop(process* Processes, int p_size);

void should_process_restart(process* p);



