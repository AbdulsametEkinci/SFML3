#pragma once
#include "../World/EntityId.hpp"
#include <algorithm>
#include <deque>
#include <optional>

namespace Gameplay
{
// FIFO service for all idle workers; one target search is dispatched per frame.
class WorkerAcquisitionQueue
{
public:
    void enqueue(EntityId worker)
    {
        if (worker && std::find(m_pending.begin(), m_pending.end(), worker) == m_pending.end())
            m_pending.push_back(worker);
    }
    void remove(EntityId worker)
    {
        m_pending.erase(std::remove(m_pending.begin(), m_pending.end(), worker), m_pending.end());
    }
    [[nodiscard]] std::optional<EntityId> take()
    {
        if (m_pending.empty()) return std::nullopt;
        const auto worker = m_pending.front();
        m_pending.pop_front();
        return worker;
    }
    [[nodiscard]] std::size_t size() const { return m_pending.size(); }
    void clear() { m_pending.clear(); }
private:
    std::deque<EntityId> m_pending;
};
}
