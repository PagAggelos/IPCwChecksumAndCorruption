#include "../headers/chan.hpp"

chan_args_t* InitChanArgs(float corrupt_propability, slot_t* direction_1, slot_t* direction_2)
{
    chan_args_t* temp = new chan_args_t;
    if (temp == nullptr)
        throw std::runtime_error("Failed to initialize chan_args\n");
    temp->corrupt_propability = corrupt_propability;
    temp->input = direction_1;
    temp->output = direction_2;

    return temp;
}

void DestroyChanArgs(chan_args_t* chan_args)
{
    delete chan_args;
}


void *Chan(void* arg)
{
    using namespace std;
    chan_args_t* my_args = static_cast<chan_args_t*>(arg);

    while(true)
    {
        message_t new_message = ReceiveMessage(my_args->input);

        //corrupt

        SendMessage(new_message, my_args->output);

        if (new_message.state == Term)
            break;
    }

    return nullptr;
}