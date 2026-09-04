#pragma once

#include <functional>
#include <utility>
#include <vector>

namespace Events
{
// A single typed event channel. Subscribers opt in to one event type; publish
// delivers to all of them. It carries no gameplay behavior and no ownership
// of the event payloads (they remain frame-owned immutable facts).
//
// This is intentionally small: a typed app-level signal, not a global bus.
// Hold the channel where its domain lives (e.g. GamePresenter owns the
// gameplay->presentation publisher) so it does not become a god-object.
template <typename T>
class Signal
{
public:
    using Handler = std::function<void(const T&)>;

    void subscribe(Handler handler)
    {
        m_handlers.push_back(std::move(handler));
    }

    void publish(const T& event) const
    {
        for (const Handler& handler : m_handlers)
        {
            if (handler)
            {
                handler(event);
            }
        }
    }

private:
    std::vector<Handler> m_handlers;
};
}
