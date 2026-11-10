#include "process.hpp"

void Process(size_t my_number, const std::string& shmem_name)
{
    using namespace std;
    shared_memory_t* shmem = AttachToSharedMemory(shmem_name);

    process_args_t arg1;
    process_args_t arg2;
    if (my_number == 1)
    {
        arg1.my_number = my_number; arg1.my_slot = &shmem->p1_to_enc1; arg1.term_slot = nullptr;
        arg2.my_number = my_number; arg2.my_slot = &shmem->enc1_to_p1; arg2.term_slot = &shmem->p1_to_enc1;
    }
    else if (my_number == 2)
    {
        arg1.my_number = my_number; arg1.my_slot = &shmem->p2_to_enc2; arg1.term_slot = nullptr;
        arg2.my_number = my_number; arg2.my_slot = &shmem->enc2_to_p2; arg2.term_slot = &shmem->p2_to_enc2;
    }
    else
        throw runtime_error("process number can only be one or two\n");

    pthread_t p_to_enc; pthread_t enc_to_p;

    pthread_create(&enc_to_p, NULL, ReceiveInterface, static_cast<void*> (&arg2));
    pthread_create(&p_to_enc, NULL, SendInterface, static_cast<void*> (&arg1));

    pthread_join(enc_to_p, NULL);

    pthread_cancel(p_to_enc);
    pthread_join(p_to_enc, NULL);

    sem_post(&shmem->processes_finished);

    DetachSharedMemory(shmem);

    cout << "Shutting down";
}

void* SendInterface(void* arg)
{
    using namespace std;
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    process_args_t* my_args = static_cast<process_args_t*> (arg);

    cout << "\tYou are connected!\nYou can start your conversation\nbut keep messages below 1024 characters please :)\n";

    int sequence_id = 0;
    while(true)
    {
        pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
        sequence_id++;
        string str_msg;
        
        cout << to_string(my_args->my_number) + ": " ;

        getline(cin, str_msg);

        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

        if (str_msg.length() > 1024)
        {
            cout << "Message can't be over 1024 characters\n";
            continue;
        }

        answer_states_t state = answer_states_t::None;
        if (str_msg == "TERM")
            state = answer_states_t::TermReq;

        message_t msg = InitMessage(my_args->my_number, str_msg.length(), str_msg, 0, state);

        SendMessage(msg, my_args->my_slot);

        if (state == answer_states_t::TermReq)
        {
            break;
        }
    }
    return nullptr;
}

void* ReceiveInterface(void* arg)
{
    using namespace std;
    process_args_t* my_args = static_cast<process_args_t*> (arg);

    while(true)
    {
        message_t msg = ReceiveMessage(my_args->my_slot);

        switch (msg.state)
        {
            case answer_states_t::Failed:
                cout << "\nFailed to send: " << msg.msg << endl;
                break;
            case answer_states_t::TermReq:
                cout << "\n\t Sender " << msg.sender << " :requested shutdown\n";
                msg.state = answer_states_t::TermAck;
                SendMessage(msg, my_args->term_slot);
                return nullptr;
            case answer_states_t::TermAck:
                cout << "\n\tShutdown acknowledged\n";
                SendMessage(msg, my_args->term_slot);
                return nullptr;
            default:
                cout << "\n" << to_string(msg.sender) << ": " << msg.msg << "\n" << to_string(my_args->my_number) << ": ";
        }
            
    }
    return nullptr;
}