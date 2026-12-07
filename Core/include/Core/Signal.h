/*********************************************************************
 * @file Signal.h
 * @brief 通用信号，供业务层通知状态变化，不依赖任何第三方库
 *********************************************************************/
#pragma once

#include <cstdint>
#include <functional>
#include <memory>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/**
 * @brief 无参、无返回值的信号
 *
 * 连接只保存处理函数，不检测订阅方寿命：订阅方必须在自身析构时断开，
 * 否则信号发射时会调用已销毁对象。连接句柄在信号销毁后失效。
 *
 * 发射期间可以断开连接：内部遍历处理函数表的副本，不做重入保护，
 * 无限递归由处理函数自己避免（改状态前先判断是否真的需要改）。
 */
class CADPRACTICE_CORE_API Signal
{
public:
	/** @brief 连接句柄，只在所属信号存活期间有效 */
	using ConnectionId = std::uint64_t;

	Signal();
	~Signal();

	Signal(const Signal&) = delete;
	Signal& operator=(const Signal&) = delete;

	/**
	 * @brief 注册处理函数
	 * @param handler 处理函数，不得在内部修改信号所属对象的状态
	 * @return 连接句柄，用于断开
	 */
	ConnectionId Connect(std::function<void()> handler);

	/**
	 * @brief 断开连接
	 * @param id 连接句柄，已失效时忽略
	 */
	void Disconnect(ConnectionId id);

	/** @brief 通知全部处理函数 */
	void Emit() const;

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
