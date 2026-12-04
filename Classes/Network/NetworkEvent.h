#pragma once

#include "Network/NetworkTypes.h"

#include <string>


struct NetworkEvent
{
    NetworkEventType type = NetworkEventType::Error;
    std::string payload;
    int errorCode = 0;
    std::string message;
};
