#pragma once

#include <iostream>
#include <pthread.h>
#include <stdexcept>
#include <semaphore.h>
#include <cstdint>
#include <cstddef>
#include <sys/mman.h>

#include "shared_memory.hpp"


typedef struct process_args_t
{
    size_t my_number;
    
    slot_t* my_slot;
    slot_t* term_slot;
} process_args_t;



void Process(size_t my_number, const std::string& shmem_name);

void* SendInterface(void* arg);
void* ReceiveInterface(void* arg);