#include "Core/Commands.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "Core/Scene.h"
#include "Entity.h"
#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"
#include "Geometry/ShapeReader.h"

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
	: m_scene(scene)
{
}

AddPrimitiveCommand::~AddPrimitiveCommand() = default;

bool AddPrimitiveCommand::Execute()
{
	// 标识非零表示已执行过，重复执行会留下无人记录的实体
	if (m_id != 0)
		return false;

	const Geometry::Point anchor = AnchorOf(m_scene.AcquirePlacementOrdinal());
	Geometry::Shape shape = BuildShape(anchor);

	if (shape.IsEmpty())
		return false;

	m_id = m_scene.AddShape(shape);

	return true;
}

void AddPrimitiveCommand::Undo()
{
	if (m_entity != nullptr)
		return;

	m_entity = m_scene.TakeEntity(m_id);
}

void AddPrimitiveCommand::Redo()
{
	if (m_entity == nullptr)
		return;

	m_scene.ReplaceEntity(m_id, std::move(m_entity));
	m_entity.reset();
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

RemoveEntitiesCommand::RemoveEntitiesCommand(Scene& scene, std::vector<EntityId> ids)
	: m_scene(scene)
	, m_ids(std::move(ids))
{
}

RemoveEntitiesCommand::~RemoveEntitiesCommand() = default;

bool RemoveEntitiesCommand::Execute()
{
	// 已经取走过实体时不再重复取：那会先销毁手里这批实体，它们再也放不回去。
	if (!m_entities.empty())
		return false;

	m_entities = m_scene.TakeEntities(m_ids);

	return !m_entities.empty();
}

void RemoveEntitiesCommand::Undo()
{
	if (m_entities.empty())
		return;

	m_scene.ReplaceEntities(std::move(m_entities));
	m_entities.clear();
}

void RemoveEntitiesCommand::Redo()
{
	Execute();
}

ClearEntitiesCommand::ClearEntitiesCommand(Scene& scene)
	: m_scene(scene)
{
}

ClearEntitiesCommand::~ClearEntitiesCommand() = default;

bool ClearEntitiesCommand::Execute()
{
	// 已经取走过实体时不再重复取：那会先销毁手里这批实体，它们再也放不回去。
	if (!m_entities.empty())
		return false;

	const std::vector<EntityId> ids = m_scene.GetEntityIds();
	m_entities = m_scene.TakeEntities(ids);

	return !m_entities.empty();
}

void ClearEntitiesCommand::Undo()
{
	if (m_entities.empty())
		return;

	m_scene.ReplaceEntities(std::move(m_entities));
	m_entities.clear();
}

void ClearEntitiesCommand::Redo()
{
	Execute();
}

namespace
{
	/** @brief 把几何模块的读取状态映射为本模块的导入状态 */
	ImportStatus ToImportStatus(Geometry::ReadStatus status)
	{
		switch (status)
		{
		case Geometry::ReadStatus::Success:
			return ImportStatus::Success;
		case Geometry::ReadStatus::FileNotFound:
			return ImportStatus::FileNotFound;
		case Geometry::ReadStatus::UnsupportedFormat:
			return ImportStatus::UnsupportedFormat;
		case Geometry::ReadStatus::ParseFailed:
			return ImportStatus::ParseFailed;
		}

		return ImportStatus::ParseFailed;
	}
}

ImportShapesCommand::ImportShapesCommand(Scene& scene, const std::string& path)
	: m_scene(scene)
{
	Geometry::ReadResult result = Geometry::ReadShapeFile(path);

	m_status = ToImportStatus(result.status);
	m_shapes = std::move(result.shapes);
}

ImportShapesCommand::~ImportShapesCommand() = default;

std::vector<std::string> ImportShapesCommand::SupportedExtensions()
{
	return Geometry::SupportedReadExtensions();
}

ImportStatus ImportShapesCommand::GetStatus() const
{
	return m_status;
}

bool ImportShapesCommand::Execute()
{
	// 读取失败的命令即使被误交进来也不得入栈：它没有任何可撤销的内容
	if (m_status != ImportStatus::Success || m_shapes.empty())
		return false;

	// 已经取走过实体时不再重复加：那会留下两批无人记录的实体
	if (!m_entities.empty() || !m_ids.empty())
		return false;

	m_ids = m_scene.AddShapes(m_shapes);

	return !m_ids.empty();
}

void ImportShapesCommand::Undo()
{
	if (m_ids.empty())
		return;

	// 收回的实体自己持有，重做时按原标识放回：标识不因撤销重做而改变。
	// m_ids 保留，它是重做要用的原标识。
	m_entities = m_scene.TakeEntities(m_ids);
}

void ImportShapesCommand::Redo()
{
	if (m_entities.empty())
		return;

	m_scene.ReplaceEntities(std::move(m_entities));
	m_entities.clear();
}

CADPRACTICE_CORE_NAMESPACE_END
