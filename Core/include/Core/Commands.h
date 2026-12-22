/*********************************************************************
 * @file Commands.h
 * @brief 可撤销的状态变更
 *********************************************************************/
#pragma once

#include <map>
#include <memory>
#include <vector>

#include "Core/Command.h"
#include "Core/CoreModule.h"
#include "Core/EntityId.h"

namespace Geometry
{
class Shape;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Entity;
class Scene;

/**
 * @brief 加入一批形状，一次执行、一步撤销
 *
 * 只负责把给定形状放进场景，不决定造什么形状、摆在哪里——那是业务层的判断。
 * 因此布尔运算、草图等将来产生的形状同样可以走本命令，不必新增命令类。
 */
class CADPRACTICE_CORE_API AddShapesCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 * @param shapes 要加入的形状，空列表时 Execute 返回 false
	 */
	AddShapesCommand(Scene& scene, std::vector<Geometry::Shape> shapes);
	~AddShapesCommand() override;

	bool Execute() override;
	void Undo() override;
	void Redo() override;

	/**
	 * @brief 取本命令加入的实体标识
	 *
	 * 供业务层在入栈后取得新标识；未执行时为空。
	 *
	 * @return 标识列表，与构造时传入的形状同序
	 */
	const std::vector<EntityId>& GetEntityIds() const;

private:
	Scene& m_scene;
	std::vector<Geometry::Shape> m_shapes;
	std::vector<EntityId> m_ids;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

/**
 * @brief 移除一批实体，一次执行、一步撤销
 *
 * 单个实体只是本命令元素数为 1 的特例，清空则是元素为全部实体的特例，
 * 因此不为它们单开命令类。
 */
class CADPRACTICE_CORE_API RemoveEntitiesCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 * @param ids 要移除的实体标识，顺序无关；不存在的与重复的均忽略
	 */
	RemoveEntitiesCommand(Scene& scene, std::vector<EntityId> ids);
	~RemoveEntitiesCommand() override;

	bool Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	std::vector<EntityId> m_ids;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

/**
 * @brief 替换一批场景中的同标识实体，一次执行、一步撤销
 *
 * 只负责把新实体换入、把旧实体收回；新形状怎么算由业务层决定。
 * 命令只持有实体，不认识平移、旋转等具体变换。
 */
class CADPRACTICE_CORE_API ReplaceEntitiesCommand final : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 * @param entities 替换后的实体，按标识替换场景中已有的同标识实体；不存在的标识跳过
	 */
	ReplaceEntitiesCommand(Scene& scene, std::map<EntityId, std::unique_ptr<Entity>> entities);
	~ReplaceEntitiesCommand() override;

	bool Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	std::map<EntityId, std::unique_ptr<Entity>> m_newEntities;
	std::map<EntityId, std::unique_ptr<Entity>> m_oldEntities;
};

CADPRACTICE_CORE_NAMESPACE_END
