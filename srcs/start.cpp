#include "../headers/start.hpp"

void Start(float corrupt_propability, size_t tries, const std::string& shmem_name)
{
    shared_memory_t* shmem = GenerateSharedMemory(shmem_name);
    InitializeSharedMemory(shmem);
    
    auto run_enc_threads = [&](enc_args_t* args1, enc_args_t* args2)
    {
        pthread_t chan_to_out; pthread_t out_to_chan;
        pthread_create(&chan_to_out, NULL, Enc, static_cast<void*> (args1)); 
        pthread_create(&out_to_chan, NULL, Enc, static_cast<void*> (args2));
        pthread_join(chan_to_out, NULL); pthread_join(out_to_chan, NULL);
    };

    for (size_t i = 1 ; i <= 2 ; i++)
    {
        pid_t p = fork();
        if (p < 0)
        {
            throw std::runtime_error("Failed to fork\n");
        }
        else if (p == 0)
        {
            inner_proccess_communicator_t* communicator = InitInnerProcessCommunicator();
            EncoderSlots slots = GetEncoderSlots(shmem, i);

            enc_args_t* args1 = InitEncArgs(i, tries, false, slots.from_user, slots.to_channel, slots.to_user, communicator);
            enc_args_t* args2 = InitEncArgs(i, tries, true, slots.from_channel, slots.to_user, slots.to_channel, communicator);
            run_enc_threads(args1, args2);
            
            DestroyEncArgs(args1); DestroyEncArgs(args2);
            sem_destroy(&communicator->answer_sem);
            delete communicator;

            DetachSharedMemory(shmem);

            exit(0); 
        }
    }

    pid_t p = fork();
    if (p < 0)
    {
        throw std::runtime_error("Failed to fork\n");
    }
    else if (p == 0)
    {
        chan_args_t* args1 = InitChanArgs(corrupt_propability, &shmem->enc1_to_chan, &shmem->chan_to_enc2);
        chan_args_t* args2 = InitChanArgs(corrupt_propability, &shmem->enc2_to_chan, &shmem->chan_to_enc1);
        
        pthread_t enc1_to_enc2; pthread_t enc2_to_enc1; 
        pthread_create(&enc1_to_enc2, NULL, Chan, static_cast<void*> (args1));
        pthread_create(&enc2_to_enc1, NULL, Chan, static_cast<void*> (args2));

        pthread_join(enc1_to_enc2, NULL); pthread_join(enc2_to_enc1, NULL);

        DestroyChanArgs(args1); DestroyChanArgs(args2);
        DetachSharedMemory(shmem);

        exit(0);
    }

    for (int i = 0; i < 3; ++i)
        waitpid(-1, NULL, 0);

    for (int i = 0; i < 2; ++i)
    {
        while (sem_wait(&shmem->processes_finished) == -1)
        {
            if (errno != EINTR)
                throw std::runtime_error("sem_wait failed");
        }
    }

    DestroySharedMemory(shmem);

    sem_destroy(&shmem->processes_finished);

    DetachSharedMemory(shmem);
    UnlinkSharedMemory(shmem_name);
}