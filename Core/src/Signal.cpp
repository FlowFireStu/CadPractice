#include "Core/Signal.h"

#include <algorithm>
#include <utility>
#include <vector>

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Signal::Impl
{
public:
	/** @brief 一条连接；断开时置为非活跃，正在发射的快照据此跳过 */
	struct Slot
	{
		std::function<void()> fun;
		bool active = true;
	};

	/** @brief 处理函数表，按连接顺序保存 */
	std::vector<std::pair<ConnectionId, std::shared_ptr<Slot>>> slots;

	ConnectionId nextId = 1;
};

Signal::Signal()
	: m_impl(std::make_unique<Impl>())
{
}

Signal::~Signal() = default;

Signal::ConnectionId Signal::Connect(std::function<void()> fun)
{
	if (!fun)
		return 0;

	const ConnectionId id = m_impl->nextId++;
	std::shared_ptr<Impl::Slot> slot = std::make_shared<Impl::Slot>();
	slot->fun = std::move(fun);
	m_impl->slots.emplace_back(id, std::move(slot));

	return id;
}

void Signal::Disconnect(ConnectionId id)
{
	const auto it = std::find_if(
		m_impl->slots.begin(),
		m_impl->slots.end(),
		[id](const auto& slot) { return slot.first == id; });

	if (it != m_impl->slots.end())
	{
		it->second->active = false;
		m_impl->slots.erase(it);
	}
}

void Signal::Emit() const
{
	// 快照条目句柄而非处理函数：处理函数里断开连接会置条目非活跃并修改原表
	std::vector<std::shared_ptr<Impl::Slot>> snapshot;
	snapshot.reserve(m_impl->slots.size());

	for (const auto& entry : m_impl->slots)
	{
		snapshot.push_back(entry.second);
	}

	for (const auto& slot : snapshot)
	{
		if (slot->active)
		{
			slot->fun();
		}
	}
}

CADPRACTICE_CORE_NAMESPACE_END
