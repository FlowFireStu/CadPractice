/*********************************************************************
 * @file Command.h
 * @brief 可执行、可撤销的业务操作抽象接口
 *
 * 本接口不认识任何业务对象：命令自己持有它需要操作的东西，因此同一个
 * 命令栈可以服务任意业务。具体命令见 Commands.h。
 *
 * 三个方法职责不重叠，命令内部不需要任何"是否首次执行"的判据：
 * - Execute 首次执行
 * - Undo    撤销，恢复到执行前的状态
 * - Redo    重做，恢复到撤销前的状态
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 可执行、可撤销的操作 */
class CADPRACTICE_CORE_API Command
{
public:
	Command() = default;
	virtual ~Command() = default;

	// 命令只经 std::unique_ptr 持有，地址恒定，因此禁止拷贝与移动。
	// 基类删掉后，派生类的隐式拷贝与移动也随之变为 deleted，不必重复声明。
	Command(const Command&) = delete;
	Command& operator=(const Command&) = delete;
	Command(Command&&) = delete;
	Command& operator=(Command&&) = delete;

	/** @brief 首次执行 */
	virtual void Execute() = 0;

	/** @brief 撤销，恢复到执行前的状态 */
	virtual void Undo() = 0;

	/** @brief 重做，恢复到撤销前的状态 */
	virtual void Redo() = 0;
};

CADPRACTICE_CORE_NAMESPACE_END
