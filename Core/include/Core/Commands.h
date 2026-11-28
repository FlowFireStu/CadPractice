/*********************************************************************
 * @file Commands.h
 * @brief 业务操作的具体命令
 *********************************************************************/
#pragma once

#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "Core/Command.h"
#include "Core/CoreModule.h"
#include "Core/EntityId.h"

namespace Geometry
{
class Shape;
struct Point;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Entity;
class Scene;

/**
 * @brief 新增图元命令的骨架
 *
 * 承担标识铸造、摆放位置、实体入表与撤销重做，派生类只实现 BuildShape。
 */
class CADPRACTICE_CORE_API AddPrimitiveCommand : public Command
{
public:
	/**
	 * @brief 构造命令
	 * @param scene 目标场景，本命令只使用不拥有
	 */
	explicit AddPrimitiveCommand(Scene& scene);
	~AddPrimitiveCommand() override;

	void Execute() override;
	void Undo() override;
	void Redo() override;

protected:
	/**
	 * @brief 按摆放锚点构造图元
	 * @param anchor 摆放锚点，语义由图元自己解释
	 * @return 图元形状，构造失败时为空形状
	 */
	virtual Geometry::Shape BuildShape(const Geometry::Point& anchor) const = 0;

private:
	Scene& m_scene;
	EntityId m_id = 0;
	std::unique_ptr<Entity> m_entity;
};

/** @brief 添加长方体 */
class CADPRACTICE_CORE_API AddBoxCommand final : public AddPrimitiveCommand
{
public:
	explicit AddBoxCommand(Scene& scene);

protected:
	Geometry::Shape BuildShape(const Geometry::Point& anchor) const override;
};

/** @brief 添加圆柱 */
class CADPRACTICE_CORE_API AddCylinderCommand final : public AddPrimitiveCommand
{
public:
	explicit AddCylinderCommand(Scene& scene);

protected:
	Geometry::Shape BuildShape(const Geometry::Point& anchor) const override;
};

/** @brief 添加球 */
class CADPRACTICE_CORE_API AddSphereCommand final : public AddPrimitiveCommand
{
public:
	explicit AddSphereCommand(Scene& scene);

protected:
	Geometry::Shape BuildShape(const Geometry::Point& anchor) const override;
};

/** @brief 添加线段 */
class CADPRACTICE_CORE_API AddLineCommand final : public AddPrimitiveCommand
{
public:
	explicit AddLineCommand(Scene& scene);

protected:
	Geometry::Shape BuildShape(const Geometry::Point& anchor) const override;
};

/** @brief 添加矩形 */
class CADPRACTICE_CORE_API AddRectangleCommand final : public AddPrimitiveCommand
{
public:
	explicit AddRectangleCommand(Scene& scene);

protected:
	Geometry::Shape BuildShape(const Geometry::Point& anchor) const override;
};

/** @brief 移除一个实体，撤销时按原标识放回 */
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
	Scene& m_scene;
	EntityId m_id = 0;
	std::unique_ptr<Entity> m_entity;
};

/**
 * @brief 移除一批实体，一次执行、一步撤销
 *
 * 与逐个执行 RemoveEntityCommand 的区别是信号只发一次、撤销只回退一步。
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

	void Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	std::vector<EntityId> m_ids;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

/** @brief 移除全部实体，撤销时按原标识逐个放回 */
class CADPRACTICE_CORE_API ClearEntitiesCommand final : public Command
{
public:
	explicit ClearEntitiesCommand(Scene& scene);
	~ClearEntitiesCommand() override;

	void Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

CADPRACTICE_CORE_NAMESPACE_END
