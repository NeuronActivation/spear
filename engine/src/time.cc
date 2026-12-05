#include <spear/time.hh>

#include <SDL3/SDL_timer.h>

#include <algorithm>

namespace spear
{

Time::Time()
    : m_last(SDL_GetPerformanceCounter())
{
}

void Time::updateFromMain(float delta_time)
{
    std::vector<std::function<void()>> due;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_currentTime += delta_time;

        for (auto& event : m_events)
        {
            // Event in period.
            if (m_currentTime >= event.start && m_currentTime <= event.end && !event.active)
            {
                event.active = true;
                due.push_back(event.callback);
            }
        }

        // Event done.
        m_events.erase(
                std::remove_if(m_events.begin(), m_events.end(), [&](const Event& e)
                               { return m_currentTime > e.end; }),
                m_events.end());
    }

    // Run outside the lock so a callback can add events without deadlocking.
    for (auto& callback : due)
    {
        callback();
    }
}

float Time::getDeltaTime()
{
    uint64_t now = SDL_GetPerformanceCounter();
    float delta_time = static_cast<float>(now - m_last) / SDL_GetPerformanceFrequency();
    m_last = now;
    return delta_time;
}

void Time::delay(uint32_t ms)
{
    SDL_Delay(ms);
}

} // namespace spear
