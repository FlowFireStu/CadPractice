#include "Core/Signal.h"

#include <algorithm>
#include <utility>
#include <vector>

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Signal::Impl
{
public:
	/** @brief 处理函数表，按连接顺序保存 */
	std::vector<std::pair<ConnectionId, std::function<void()>>> handlers;

	ConnectionId nextId = 1;
};

Signal::Signal()
	: m_impl(std::make_unique<Impl>())
{
}

Signal::~Signal() = default;

Signal::ConnectionId Signal::Connect(std::function<void()> handler)
{
	if (!handler)
		return 0;

	const ConnectionId id = m_impl->nextId++;
	m_impl->handlers.emplace_back(id, std::move(handler));

	return id;
}

void Signal::Disconnect(ConnectionId id)
{
	const auto it = std::find_if(
		m_impl->handlers.begin(),
		m_impl->handlers.end(),
		[id](const auto& entry) { return entry.first == id; });

	if (it != m_impl->handlers.end())
	{
		m_impl->handlers.erase(it);
	}
}

void Signal::Emit() const
{
	// 拷贝处理函数表：处理函数里断开连接会修改原表，直接遍历会失效
	const std::vector<std::pair<ConnectionId, std::function<void()>>> snapshot = m_impl->handlers;

	for (const auto& entry : snapshot)
	{
		entry.second();
	}
}

CADPRACTICE_CORE_NAMESPACE_END
