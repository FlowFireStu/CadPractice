/*********************************************************************
 * @file SignalBridge.h
 * @brief 把业务层信号转成 Qt 信号，窗口层只订阅 Qt 信号
 *
 * 内部头文件，不属于 UserInterface 的公共接口。
 *********************************************************************/
#pragma once

#include <QObject>

#include "Core/Signal.h"
#include "UserInterface/UserInterfaceModule.h"

namespace Core
{
class AppSignals;
}

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/**
 * @brief 业务信号的 Qt 转发器
 *
 * 窗口层只 connect 本类的信号，不直接接触 Core::Signal 的连接与断开。
 * 断开在析构里完成，因此本对象必须比它所订阅的 AppSignals 先析构。
 */
class SignalBridge : public QObject
{
	Q_OBJECT

public:
	/**
	 * @brief 构造并订阅全部业务信号
	 * @param appSignals 业务信号，本对象只使用不拥有
	 * @param parent 父对象，本对象不挂到任何父对象上，由持有者控制寿命
	 */
	explicit SignalBridge(Core::AppSignals& appSignals, QObject* parent = nullptr);
	~SignalBridge() override;

	SignalBridge(const SignalBridge&) = delete;
	SignalBridge& operator=(const SignalBridge&) = delete;

signals:
	/** @brief 实体集合发生变化 */
	void entitiesChanged();

	/** @brief 选择模式发生变化 */
	void selectionModeChanged();

	/** @brief 悬停目标发生变化 */
	void hoverChanged();

	/** @brief 选中集合发生变化 */
	void selectionChanged();

	/** @brief 撤销或重做的可用性发生变化 */
	void undoStateChanged();

private:
	Core::AppSignals& m_appSignals;
	Core::Signal::ConnectionId m_entitiesId = 0;
	Core::Signal::ConnectionId m_selectionModeId = 0;
	Core::Signal::ConnectionId m_hoverId = 0;
	Core::Signal::ConnectionId m_selectionId = 0;
	Core::Signal::ConnectionId m_undoStateId = 0;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
