#include "Core/Commands.h"

#include <cstdint>
#include <utility>

#include "Core/Scene.h"
#include "Entity.h"
#include "Geometry/Point.h"
#include "Geometry/Shape.h"
#include "Geometry/ShapeFactory.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

namespace
{
	/** @brief 默认长方体尺寸 */
	constexpr double DefaultBoxSize = 100.0;

	/** @brief 默认摆放间距，保证相邻实体不重叠 */
	constexpr double DefaultBoxSpacing = 150.0;

	/** @brief 每行摆放几个 */
	constexpr std::uint64_t BoxesPerRow = 3;

	/**
	 * @brief 按已有序号推算摆放位置
	 *
	 * 不访问任何对象状态，属于本实现文件的布局规则，因此放在匿名命名空间。
	 * 等将来允许用户指定位置时，由带位置参数的命令取代。
	 *
	 * @param ordinal 从 0 开始的序号
	 * @return 该序号对应的角点位置
	 */
	Geometry::Point LayoutOf(std::uint64_t ordinal)
	{
		const std::uint64_t column = ordinal % BoxesPerRow;
		const std::uint64_t row = ordinal / BoxesPerRow;

		return Geometry::Point{
			static_cast<double>(column) * DefaultBoxSpacing,
			static_cast<double>(row) * DefaultBoxSpacing,
			0.0
		};
	}
}

AddBoxCommand::AddBoxCommand(Scene& scene)
	: scene(scene)
{
}

AddBoxCommand::~AddBoxCommand() = default;

void AddBoxCommand::Execute()
{
	// 标识非零表示本命令已经执行过。重复执行会在场景里留下一个无人记录的
	// 实体：它撤不掉，重做也会覆盖标识。
	if (id != 0)
		return;

	const Geometry::Point corner = LayoutOf(static_cast<std::uint64_t>(scene.GetCount()));
	Geometry::Shape box = Geometry::MakeBox(corner, DefaultBoxSize, DefaultBoxSize, DefaultBoxSize);

	id = scene.AddEntity(std::make_unique<Entity>(std::move(box)));
}

void AddBoxCommand::Undo()
{
	if (entity != nullptr)
		return;

	entity = scene.TakeEntity(id);
}

void AddBoxCommand::Redo()
{
	if (entity == nullptr)
		return;

	scene.ReplaceEntity(id, std::move(entity));
	entity.reset();
}

RemoveEntityCommand::RemoveEntityCommand(Scene& scene, EntityId id)
	: scene(scene)
	, id(id)
{
}

RemoveEntityCommand::~RemoveEntityCommand() = default;

void RemoveEntityCommand::Execute()
{
	if (entity != nullptr)
		return;

	entity = scene.TakeEntity(id);
}

void RemoveEntityCommand::Undo()
{
	if (entity == nullptr)
		return;

	scene.ReplaceEntity(id, std::move(entity));
	entity.reset();
}

void RemoveEntityCommand::Redo()
{
	Execute();
}

ClearEntitiesCommand::ClearEntitiesCommand(Scene& scene)
	: scene(scene)
{
}

ClearEntitiesCommand::~ClearEntitiesCommand() = default;

void ClearEntitiesCommand::Execute()
{
	// 已经取走过实体时不再重复取：那会先销毁手里这批实体，它们再也放不回去。
	if (!entities.empty())
		return;

	for (const EntityId id : scene.GetEntityIds())
	{
		entities.emplace_back(id, scene.TakeEntity(id));
	}
}

void ClearEntitiesCommand::Undo()
{
	if (entities.empty())
		return;

	// 逆序放回：移除时是升序，放回时逆序，与容器操作的实际顺序对称。
	for (auto it = entities.rbegin(); it != entities.rend(); ++it)
	{
		scene.ReplaceEntity(it->first, std::move(it->second));
	}

	entities.clear();
}

void ClearEntitiesCommand::Redo()
{
	Execute();
}

CADPRACTICE_CORE_NAMESPACE_END
