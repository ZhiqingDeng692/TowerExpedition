#pragma once

#include "Network/NetworkEvent.h"

#include <cstddef>
#include <mutex>
#include <queue>
#include <utility>
#include <vector>


// Transfers events from network workers to the Cocos2d-x main thread.
class NetworkEventQueue
{
public:
    void push(NetworkEvent event)
    {
        std::lock_guard<std::mutex> lock(mutex);
        events.push(std::move(event));
    }

    bool tryPop(NetworkEvent& event)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (events.empty())
        {
            return false;
        }

        event = std::move(events.front());
        events.pop();
        return true;
    }

    std::vector<NetworkEvent> drain()
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<NetworkEvent> result;
        result.reserve(events.size());

        while (!events.empty())
        {
            result.push_back(std::move(events.front()));
            events.pop();
        }

        return result;
    }

    std::size_t size() const
    {
        std::lock_guard<std::mutex> lock(mutex);
        return events.size();
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::queue<NetworkEvent> empty;
        events.swap(empty);
    }

private:
    mutable std::mutex mutex;
    std::queue<NetworkEvent> events;
};
