#pragma once

#include <string>
#include <stdexcept>
#include <pthread.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <cstdlib>

#include "shared_memory.hpp"
#include "enc.hpp"
#include "chan.hpp"

void Start(float corrupt_propability, size_t tries, const std::string& shmem_name);