#include "Core/SceneEditor.h"

#include <cstdint>
#include <utility>

#include "Core/AppSignals.h"
#include "Core/Commands.h"
#include "Core/Scene.h"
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

class SceneEditor::Impl
{
public:
	Impl(SceneEditor& editor, Scene& scene, AppSignals& appSignals)
		: editor(editor)
		, scene(scene)
		, appSignals(appSignals)
	{
	}

	/** @brief 铸造一个放置序号，单调递增、永不复用 */
	std::uint64_t AcquirePlacementOrdinal();

	/**
	 * @brief 把形状放进场景并入历史
	 * @param shape 形状，为空时不入场景
	 * @return 新实体标识；空形状返回 0
	 */
	EntityId AddShape(const Geometry::Shape& shape);

	SceneEditor& editor;
	Scene& scene;
	AppSignals& appSignals;

	/** @brief 只增不减，删除实体后不回退 */
	std::uint64_t nextPlacementOrdinal = 0;
};

std::uint64_t SceneEditor::Impl::AcquirePlacementOrdinal()
{
	return nextPlacementOrdinal++;
}

EntityId SceneEditor::Impl::AddShape(const Geometry::Shape& shape)
{
	if (shape.IsEmpty())
		return 0;

	auto command = std::make_unique<AddShapesCommand>(scene, std::vector<Geometry::Shape>{ shape });

	AddShapesCommand* added = command.get();

	editor.Apply(std::move(command));

	const std::vector<EntityId> ids = added->GetEntityIds();

	return ids.empty() ? 0 : ids.front();
}

SceneEditor::SceneEditor(Scene& scene, AppSignals& appSignals)
	: Editor(appSignals)
	, m_impl(std::make_unique<Impl>(*this, scene, appSignals))
{
}

SceneEditor::~SceneEditor() = default;

EntityId SceneEditor::AddBox()
{
	const Geometry::Point anchor = AnchorOf(m_impl->AcquirePlacementOrdinal());

	return m_impl->AddShape(Geometry::MakeBox(PlacementAt(anchor), DefaultBoxSize, DefaultBoxSize, DefaultBoxSize));
}

EntityId SceneEditor::AddCylinder()
{
	const Geometry::Point anchor = AnchorOf(m_impl->AcquirePlacementOrdinal());

	return m_impl->AddShape(Geometry::MakeCylinder(PlacementAt(anchor), DefaultCylinderRadius, DefaultCylinderHeight));
}

EntityId SceneEditor::AddSphere()
{
	const Geometry::Point anchor = AnchorOf(m_impl->AcquirePlacementOrdinal());

	// 锚点是球心，抬高一个半径让球落在摆放平面上
	const Geometry::Point center{anchor.x, anchor.y, anchor.z + DefaultSphereRadius};

	return m_impl->AddShape(Geometry::MakeSphere(center, DefaultSphereRadius));
}

EntityId SceneEditor::AddLine()
{
	const Geometry::Point anchor = AnchorOf(m_impl->AcquirePlacementOrdinal());
	const Geometry::Point to{anchor.x + DefaultLineLength, anchor.y + DefaultLineLength, anchor.z};

	return m_impl->AddShape(Geometry::MakeLine(anchor, to));
}

EntityId SceneEditor::AddRectangle()
{
	const Geometry::Point anchor = AnchorOf(m_impl->AcquirePlacementOrdinal());

	return m_impl->AddShape(Geometry::MakeRectangle(PlacementAt(anchor), DefaultRectangleSize, DefaultRectangleSize));
}

ImportStatus SceneEditor::ImportShapes(const std::string& path)
{
	Geometry::ReadResult result = Geometry::ReadShapeFile(path);

	const ImportStatus status = ToImportStatus(result.status);

	if (status != ImportStatus::Success || result.shapes.empty())
		return status == ImportStatus::Success ? ImportStatus::ParseFailed : status;

	Apply(std::make_unique<AddShapesCommand>(m_impl->scene, std::move(result.shapes)));

	return ImportStatus::Success;
}

void SceneEditor::RemoveSelected()
{
	const std::vector<EntityId> ids = m_impl->scene.GetSelectedEntityIds();

	if (ids.empty())
		return;

	Apply(std::make_unique<RemoveEntitiesCommand>(m_impl->scene, ids));
}

void SceneEditor::RemoveAll()
{
	const std::vector<EntityId> ids = m_impl->scene.GetEntityIds();

	if (ids.empty())
		return;

	Apply(std::make_unique<RemoveEntitiesCommand>(m_impl->scene, ids));
}

void SceneEditor::SelectAt(double displayX, double displayY)
{
	m_impl->scene.SelectAt(displayX, displayY);
}

void SceneEditor::CancelSelection()
{
	m_impl->scene.ClearSelection();
}

void SceneEditor::FitView()
{
	m_impl->scene.FitView();
}

std::size_t SceneEditor::GetEntityCount() const
{
	return m_impl->scene.GetEntityCount();
}

std::vector<EntitySummary> SceneEditor::GetSelectedEntities() const
{
	return m_impl->scene.GetSelectedEntities();
}

std::vector<std::string> SceneEditor::SupportedExtensions()
{
	return Geometry::SupportedReadExtensions();
}

CADPRACTICE_CORE_NAMESPACE_END
