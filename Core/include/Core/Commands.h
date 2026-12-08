/*********************************************************************
 * @file Commands.h
 * @brief 业务操作的具体命令
 *********************************************************************/
#pragma once

#include <map>
#include <memory>
#include <string>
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
 * @brief 文件导入的结果
 *
 * 与几何模块的 ReadStatus 一一对应，在本模块重新定义而非直接转发：几何模块的
 * 头文件是 Core 的私有依赖，转发会让窗口层的公共头被迫依赖几何模块。
 */
enum class ImportStatus
{
	Success,           //!< 导入成功，形状已读入待入场景
	FileNotFound,      //!< 文件不存在或不可读
	UnsupportedFormat, //!< 扩展名不在支持范围内
	ParseFailed        //!< 解析失败，或文件里没有可用的形状
};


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

	bool Execute() override;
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

/**
 * @brief 移除一批实体，一次执行、一步撤销
 *
 * 一次执行、一步撤销、只发一次信号。单个实体只是本命令元素数为 1 的特例，
 * 不必为它单独开一个类。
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

/** @brief 移除全部实体，撤销时按原标识逐个放回 */
class CADPRACTICE_CORE_API ClearEntitiesCommand final : public Command
{
public:
	explicit ClearEntitiesCommand(Scene& scene);
	~ClearEntitiesCommand() override;

	bool Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

/**
 * @brief 从文件导入形状，一次执行、一步撤销
 *
 * 读取在构造时完成，失败原因经 GetStatus 查询：命令栈会销毁执行失败的命令，
 * 若读取放在 Execute 里，失败原因就失去了存放的位置。
 *
 * Execute 只用已读入的形状、不再访问磁盘，因此文件在导入后被删改不影响重做。
 * 读入的形状自带绝对坐标，不参与自动摆放，因此不铸造放置序号。
 */
class CADPRACTICE_CORE_API ImportShapesCommand final : public Command
{
public:
	/**
	 * @brief 构造命令并读入文件
	 * @param scene 目标场景，本命令只使用不拥有
	 * @param path 文件路径
	 */
	ImportShapesCommand(Scene& scene, const std::string& path);
	~ImportShapesCommand() override;

	/** @brief 取支持的扩展名，均为小写、不含点，供文件对话框拼过滤器 */
	static std::vector<std::string> SupportedExtensions();

	/** @brief 构造时的读取结果 */
	ImportStatus GetStatus() const;

	bool Execute() override;
	void Undo() override;
	void Redo() override;

private:
	Scene& m_scene;
	ImportStatus m_status = ImportStatus::ParseFailed;
	std::vector<Geometry::Shape> m_shapes;
	std::vector<EntityId> m_ids;
	std::map<EntityId, std::unique_ptr<Entity>> m_entities;
};

CADPRACTICE_CORE_NAMESPACE_END
