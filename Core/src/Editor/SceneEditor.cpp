#include "Core/SceneEditor.h"

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include "Core/AppSignals.h"
#include "Command/Commands.h"
#include "Scene.h"
#include "Entity.h"
#include "Geometry/Boolean.h"
#include "Geometry/Direction.h"
#include "Geometry/Plane.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"
#include "Geometry/ShapeReader.h"
#include "Geometry/Transform.h"
#include "Geometry/Vector.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

namespace
{
	using Transformer = std::function<Geometry::Shape(const Geometry::Shape&)>;

	/** @brief 把本模块的坐标转成几何模块的坐标，是全项目唯一的转换点 */
	Geometry::Point ToGeometryPoint(const Point3D& point)
	{
		return Geometry::Point{ point.x, point.y, point.z };
	}

	/**
	 * @brief 由角点给出默认朝向的摆放
	 *
	 * 朝向是业务约定：目前一律取世界 Z 为法向、世界 X 为面内参考轴。
	 * 用户尚不能指定朝向，因此不放进 `Point3D`。
	 */
	Geometry::Placement PlacementAt(const Point3D& anchor)
	{
		const Geometry::Point position = ToGeometryPoint(anchor);
		const Geometry::Direction normal(0.0, 0.0, 1.0);
		const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);

		return Geometry::Placement(position, normal, referenceAxis);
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
	Impl(SceneEditor& editor, Scene& scene)
		: editor(editor)
		, scene(scene)
	{
	}

	/**
	 * @brief 把形状放进场景并入历史
	 * @param shape 形状，为空时不入场景
	 * @return 新实体标识；空形状返回 0
	 */
	EntityId AddShape(const Geometry::Shape& shape);

	/**
	 * @brief 批量变换并替换实体
	 * @param ids 实体标识，不存在的忽略
	 * @param transformer 形状变换，返回空形状的实体跳过
	 */
	void ReplaceEntities(const std::vector<EntityId>& ids, const Transformer& transformer);

	/** @brief 布尔运算的输入：去重、存在且形状非空的实体标识与形状 */
	struct EntityShapes
	{
		std::vector<EntityId> ids;
		std::vector<Geometry::Shape> shapes;
	};

	/**
	 * @brief 收集布尔运算的输入实体
	 * @param ids 实体标识，去重后按升序处理；不存在或形状为空的跳过
	 * @return 有效标识与对应形状，同序
	 */
	EntityShapes CollectEntities(const std::vector<EntityId>& ids);

	/**
	 * @brief 把布尔结果加入场景并按需移除输入
	 * @param removeIds 要移除的实体标识，空表示不保留阶段没有删除
	 * @param results 结果形状，为空时不做任何变更
	 * @return 结果是否已加入场景
	 */
	bool ApplyBooleanResult(const std::vector<EntityId>& removeIds, const std::vector<Geometry::Shape>& results);

	SceneEditor& editor;
	Scene& scene;
};

EntityId SceneEditor::Impl::AddShape(const Geometry::Shape& shape)
{
	if (shape.IsEmpty())
		return 0;

	auto command = std::make_unique<AddShapesCommand>(scene, std::vector<Geometry::Shape>{ shape });

	if (!editor.Apply(std::move(command)))
		return 0;

	const std::vector<EntityId> ids = scene.GetEntityIds();
	return ids.empty() ? 0 : ids.back();
}

SceneEditor::Impl::EntityShapes SceneEditor::Impl::CollectEntities(const std::vector<EntityId>& ids)
{
	EntityShapes result;
	const std::set<EntityId> unique(ids.begin(), ids.end());

	for (const EntityId id : unique)
	{
		const Entity* entity = scene.GetEntity(id);
		if (entity == nullptr)
			continue;

		const Geometry::Shape& shape = entity->GetShape();
		if (shape.IsEmpty())
			continue;

		result.ids.push_back(id);
		result.shapes.push_back(shape);
	}

	return result;
}

bool SceneEditor::Impl::ApplyBooleanResult(const std::vector<EntityId>& removeIds, const std::vector<Geometry::Shape>& results)
{
	if (results.empty())
		return false;

	// 先加入结果，失败时不动输入；再按保留选项移除输入。
	// 两条命令各占一步撤销，命令合并落地后再收敛为一步。
	if (!editor.Apply(std::make_unique<AddShapesCommand>(scene, results)))
		return false;

	if (!removeIds.empty())
	{
		editor.Apply(std::make_unique<RemoveEntitiesCommand>(scene, removeIds));
	}

	return true;
}

void SceneEditor::Impl::ReplaceEntities(const std::vector<EntityId>& ids, const Transformer& transformer)
{
	if (ids.empty())
		return;

	std::map<EntityId, std::unique_ptr<Entity>> replacements;

	for (const EntityId id : ids)
	{
		const Entity* entity = scene.GetEntity(id);
		if (entity == nullptr)
			continue;

		Geometry::Shape shape = transformer(entity->GetShape());
		if (shape.IsEmpty())
			continue;

		auto replacement = std::make_unique<Entity>(std::move(shape));
		replacement->SetVisible(entity->IsVisible());
		replacements.emplace(id, std::move(replacement));
	}

	if (replacements.empty())
		return;

	editor.Apply(std::make_unique<ReplaceEntitiesCommand>(scene, std::move(replacements)));
}

SceneEditor::SceneEditor(Scene& scene, AppSignals& appSignals)
	: Editor(appSignals)
	, m_impl(std::make_unique<Impl>(*this, scene))
{
}

SceneEditor::~SceneEditor() = default;

EntityId SceneEditor::AddBox(const Point3D& anchor, const Size3D& size)
{
	return m_impl->AddShape(Geometry::MakeBox(PlacementAt(anchor), size.x, size.y, size.z));
}

EntityId SceneEditor::AddCylinder(const Point3D& anchor, double radius, double height)
{
	return m_impl->AddShape(Geometry::MakeCylinder(PlacementAt(anchor), radius, height));
}

EntityId SceneEditor::AddSphere(const Point3D& center, double radius)
{
	return m_impl->AddShape(Geometry::MakeSphere(ToGeometryPoint(center), radius));
}

EntityId SceneEditor::AddLine(const Point3D& from, const Point3D& to)
{
	return m_impl->AddShape(Geometry::MakeLine(ToGeometryPoint(from), ToGeometryPoint(to)));
}

EntityId SceneEditor::AddRectangle(const Point3D& anchor, double sizeX, double sizeY)
{
	return m_impl->AddShape(Geometry::MakeRectangle(PlacementAt(anchor), sizeX, sizeY));
}

ImportStatus SceneEditor::ImportShapes(const std::string& path)
{
	Geometry::ReadResult result = Geometry::ReadShapeFile(path);

	const ImportStatus status = ToImportStatus(result.status);

	if (status != ImportStatus::Success || result.shapes.empty())
		return status == ImportStatus::Success ? ImportStatus::ParseFailed : status;

	if (!Apply(std::make_unique<AddShapesCommand>(m_impl->scene, std::move(result.shapes))))
		return ImportStatus::ApplyFailed;

	return ImportStatus::Success;
}

bool SceneEditor::FuseEntities(const std::vector<EntityId>& targetIds)
{
	const Impl::EntityShapes targets = m_impl->CollectEntities(targetIds);
	if (targets.ids.size() < 2)
		return false;

	const std::vector<Geometry::Shape> results = Geometry::Fuse(targets.shapes);
	return m_impl->ApplyBooleanResult(targets.ids, results);
}

bool SceneEditor::CutEntities(const std::vector<EntityId>& targetIds, const std::vector<EntityId>& toolIds, bool keepTools)
{
	const Impl::EntityShapes targets = m_impl->CollectEntities(targetIds);
	const Impl::EntityShapes tools = m_impl->CollectEntities(toolIds);

	if (targets.ids.empty() || tools.ids.empty())
		return false;

	const std::set<EntityId> toolSet(tools.ids.begin(), tools.ids.end());
	for (const EntityId id : targets.ids)
	{
		if (toolSet.count(id) > 0)
			return false;
	}

	const std::vector<Geometry::Shape> results = Geometry::Cut(targets.shapes, tools.shapes);
	if (results.empty())
		return false;

	std::vector<EntityId> removeIds = targets.ids;
	if (!keepTools)
	{
		removeIds.insert(removeIds.end(), tools.ids.begin(), tools.ids.end());
	}

	return m_impl->ApplyBooleanResult(removeIds, results);
}

bool SceneEditor::CommonEntities(const std::vector<EntityId>& targetIds, const std::vector<EntityId>& toolIds, bool keepTargets, bool keepTools)
{
	const Impl::EntityShapes targets = m_impl->CollectEntities(targetIds);
	const Impl::EntityShapes tools = m_impl->CollectEntities(toolIds);

	if (targets.ids.empty() || tools.ids.empty())
		return false;

	const std::set<EntityId> toolSet(tools.ids.begin(), tools.ids.end());
	for (const EntityId id : targets.ids)
	{
		if (toolSet.count(id) > 0)
			return false;
	}

	const std::vector<Geometry::Shape> results = Geometry::Common(targets.shapes, tools.shapes);
	if (results.empty())
		return false;

	std::vector<EntityId> removeIds;

	if (!keepTargets)
		removeIds.insert(removeIds.end(), targets.ids.begin(), targets.ids.end());

	if (!keepTools)
		removeIds.insert(removeIds.end(), tools.ids.begin(), tools.ids.end());

	return m_impl->ApplyBooleanResult(removeIds, results);
}

void SceneEditor::RemoveSelected()
{
	// 只删以整个实体为目标的选中项；仅选中了子形状（如某个面、某条边）的实体跳过，
	// 不能把"选中了实体的一部分"当成"选中了整个实体"。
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

void SceneEditor::TranslateEntities(const std::vector<EntityId>& ids, const Vector3D& delta)
{
	const Geometry::Vector offset(delta.x, delta.y, delta.z);
	if (offset.IsZero())
		return;

	const Transformer transformer = [offset](const Geometry::Shape& shape)
	{
		return Geometry::Translate(shape, offset);
	};
	m_impl->ReplaceEntities(ids, transformer);
}

void SceneEditor::RotateEntities(const std::vector<EntityId>& ids, const Rotation3D& rotation)
{
	const Geometry::Direction axisDirection(rotation.axisDirection.x, rotation.axisDirection.y, rotation.axisDirection.z);
	if (rotation.angleRadians == 0.0 || !axisDirection.IsValid())
		return;

	const Geometry::Point axisPoint = ToGeometryPoint(rotation.axisPoint);
	const double angle = rotation.angleRadians;
	const Transformer transformer = [axisPoint, axisDirection, angle](const Geometry::Shape& shape)
	{
		return Geometry::Rotate(shape, axisPoint, axisDirection, angle);
	};
	m_impl->ReplaceEntities(ids, transformer);
}

void SceneEditor::MirrorEntities(const std::vector<EntityId>& ids, const Plane3D& plane)
{
	const Geometry::Direction planeNormal(plane.normal.x, plane.normal.y, plane.normal.z);
	const Geometry::Point planePoint = ToGeometryPoint(plane.point);
	const Geometry::Plane mirrorPlane(planePoint, planeNormal);
	if (!mirrorPlane.IsValid())
		return;

	const Transformer transformer = [mirrorPlane](const Geometry::Shape& shape)
	{
		return Geometry::Mirror(shape, mirrorPlane);
	};
	m_impl->ReplaceEntities(ids, transformer);
}

void SceneEditor::SetSelectionMode(SelectionMode mode)
{
	m_impl->scene.SetSelectionMode(mode);
}

SelectionMode SceneEditor::GetSelectionMode() const
{
	return m_impl->scene.GetSelectionMode();
}

void SceneEditor::HoverAt(double displayX, double displayY)
{
	m_impl->scene.HoverAt(displayX, displayY);
}

void SceneEditor::ClearHover()
{
	m_impl->scene.ClearHover();
}

void SceneEditor::SelectAt(double displayX, double displayY)
{
	m_impl->scene.SelectAt(displayX, displayY);
}

void SceneEditor::ClearSelection()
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

std::vector<EntitySummary> SceneEditor::GetSelectedEntitySummaries() const
{
	return m_impl->scene.GetSelectedEntitySummaries();
}

CADPRACTICE_CORE_NAMESPACE_END
