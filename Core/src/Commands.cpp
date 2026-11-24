#include "Core/Commands.h"

#include <cstdint>
#include <utility>

#include "Core/Scene.h"
#include "Entity.h"
#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

namespace
{
	constexpr double DefaultBoxSize = 100.0;
	constexpr double DefaultCylinderRadius = 50.0;
	constexpr double DefaultCylinderHeight = 100.0;
	constexpr double DefaultSphereRadius = 50.0;
	constexpr double DefaultLineLength = 100.0;
	constexpr double DefaultRectangleSize = 100.0;

	/** @brief 摆放间距，保证相邻实体不重叠 */
	constexpr double DefaultSpacing = 150.0;

	constexpr std::uint64_t ItemsPerRow = 3;

	/** @brief 朝向由业务层决定，几何层不隐含世界系约定 */
	Geometry::Placement PlacementAt(const Geometry::Point& anchor)
	{
		return Geometry::Placement(
			anchor,
			Geometry::Direction(0.0, 0.0, 1.0),
			Geometry::Direction(1.0, 0.0, 0.0));
	}

	/** @brief 按放置序号推算摆放锚点 */
	Geometry::Point AnchorOf(std::uint64_t ordinal)
	{
		const std::uint64_t column = ordinal % ItemsPerRow;
		const std::uint64_t row = ordinal / ItemsPerRow;

		return Geometry::Point{
			static_cast<double>(column) * DefaultSpacing,
			static_cast<double>(row) * DefaultSpacing,
			0.0
		};
	}
}

AddPrimitiveCommand::AddPrimitiveCommand(Scene& scene)
	: scene(scene)
{
}

AddPrimitiveCommand::~AddPrimitiveCommand() = default;

void AddPrimitiveCommand::Execute()
{
	// 标识非零表示已执行过，重复执行会留下无人记录的实体
	if (id != 0)
		return;

	const Geometry::Point anchor = AnchorOf(scene.AcquirePlacementOrdinal());
	Geometry::Shape shape = BuildShape(anchor);

	// 构造失败时不入场景。CommandStack 无法得知本次执行没做任何事，这条命令
	// 仍会进入历史，撤销表现为空操作；当前默认尺寸都远大于引擎容差，路径不可达。
	if (shape.GetType() == Geometry::ShapeType::Unknown)
		return;

	id = scene.AddEntity(std::make_unique<Entity>(std::move(shape)));
}

void AddPrimitiveCommand::Undo()
{
	if (entity != nullptr)
		return;

	entity = scene.TakeEntity(id);
}

void AddPrimitiveCommand::Redo()
{
	if (entity == nullptr)
		return;

	scene.ReplaceEntity(id, std::move(entity));
	entity.reset();
}

AddBoxCommand::AddBoxCommand(Scene& scene)
	: AddPrimitiveCommand(scene)
{
}

Geometry::Shape AddBoxCommand::BuildShape(const Geometry::Point& anchor) const
{
	const Geometry::Placement placement = PlacementAt(anchor);

	return Geometry::MakeBox(placement, DefaultBoxSize, DefaultBoxSize, DefaultBoxSize);
}

AddCylinderCommand::AddCylinderCommand(Scene& scene)
	: AddPrimitiveCommand(scene)
{
}

Geometry::Shape AddCylinderCommand::BuildShape(const Geometry::Point& anchor) const
{
	const Geometry::Placement placement = PlacementAt(anchor);

	return Geometry::MakeCylinder(placement, DefaultCylinderRadius, DefaultCylinderHeight);
}

AddSphereCommand::AddSphereCommand(Scene& scene)
	: AddPrimitiveCommand(scene)
{
}

Geometry::Shape AddSphereCommand::BuildShape(const Geometry::Point& anchor) const
{
	// 锚点是球心，抬高一个半径让球落在摆放平面上
	const Geometry::Point center{anchor.x, anchor.y, anchor.z + DefaultSphereRadius};

	return Geometry::MakeSphere(center, DefaultSphereRadius);
}

AddLineCommand::AddLineCommand(Scene& scene)
	: AddPrimitiveCommand(scene)
{
}

Geometry::Shape AddLineCommand::BuildShape(const Geometry::Point& anchor) const
{
	const Geometry::Point to{anchor.x + DefaultLineLength, anchor.y + DefaultLineLength, anchor.z};

	return Geometry::MakeLine(anchor, to);
}

AddRectangleCommand::AddRectangleCommand(Scene& scene)
	: AddPrimitiveCommand(scene)
{
}

Geometry::Shape AddRectangleCommand::BuildShape(const Geometry::Point& anchor) const
{
	const Geometry::Placement placement = PlacementAt(anchor);

	return Geometry::MakeRectangle(placement, DefaultRectangleSize, DefaultRectangleSize);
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
