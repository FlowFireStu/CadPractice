/*********************************************************************
 * @file Commands.h
 * @brief 业务操作的具体命令
 *
 * 每个命令是"可执行、可撤销"的一次业务操作，持有它操作的对象与需要
 * 恢复的状态。命令由调用方创建，交出所有权给 CommandStack 执行。
 *
 * 三个方法职责不重叠，因此命令内部不需要"是否首次执行"的判据：
 * - Execute 首次执行，捕获恢复所需的状态
 * - Undo    撤销，恢复到执行前的状态
 * - Redo    重做，恢复到撤销前的状态
 *
 * 一条约束：命令的析构不得访问场景。场景析构时命令先被销毁，此时
 * 场景已处于半销毁状态。当前各命令析构只释放自身持有的实体，不访问
 * 场景，新增命令时须保持这一点。
 *********************************************************************/
#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "Core/Command.h"
#include "Core/CoreModule.h"
#include "Core/EntityId.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Entity;
class Scene;

/**
 * @brief 添加一个默认尺寸与位置的长方体
 *
 * 尺寸与摆放规则由业务层决定，调用方只表达"要一个长方体"。
 * 标识在首次执行时铸造，撤销与重做期间保持不变。
 */
class CADPRACTICE_CORE_API AddBoxCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 */
	explicit AddBoxCommand(Scene& scene);
	~AddBoxCommand() override;

	void Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& scene;
	EntityId id = 0;
	std::unique_ptr<Entity> entity;  // 空指针表示实体当前在场景里
};

/**
 * @brief 移除一个业务实体
 *
 * 被移除的实体由本命令持有，撤销时按原标识放回，因此外部对该标识的
 * 引用继续有效。
 */
class CADPRACTICE_CORE_API RemoveEntityCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 * @param id 要移除的实体标识
	 */
	RemoveEntityCommand(Scene& scene, EntityId id);
	~RemoveEntityCommand() override;

	void Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& scene;
	EntityId id = 0;
	std::unique_ptr<Entity> entity;  // 空指针表示实体当前在场景里
};

/**
 * @brief 移除场景内全部业务实体
 *
 * 撤销时按原标识逐个放回，顺序与移除相反，保证标识与渲染挂载都恢复。
 */
class CADPRACTICE_CORE_API ClearEntitiesCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 */
	explicit ClearEntitiesCommand(Scene& scene);
	~ClearEntitiesCommand() override;

	void Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& scene;
	std::vector<std::pair<EntityId, std::unique_ptr<Entity>>> entities;  // 空表示实体都在场景里
};

CADPRACTICE_CORE_NAMESPACE_END
