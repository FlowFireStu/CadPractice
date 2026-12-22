#include "Render/Renderer.h"

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

#include <vtkActor.h>
#include <vtkActorCollection.h>
#include <vtkMapper.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>
#include <IVtkTools_ShapeObject.hxx>
#include <IVtkTools_ShapePicker.hxx>
#include <IVtkTools_SubPolyDataFilter.hxx>
#include <IVtk_Types.hxx>

#include "Geometry/detail/OcctShapeAccess.h"
#include "Render/detail/VtkRendererAccess.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

namespace
{
	/** @brief 各高亮档位的颜色 */
	constexpr double SoftHighlightColor[3]{ 1.0, 0.75, 0.3 };
	constexpr double StrongHighlightColor[3]{ 1.0, 0.2, 0.2 };
	constexpr double DefaultHighlightColor[3]{ 1.0, 1.0, 1.0 };

	/** @brief 全部高亮档位；新增档位时在这里登记并补上 ColorOf 的颜色 */
	constexpr Render::HighlightLevel HighlightLevels[]
	{
		Render::HighlightLevel::Soft,
		Render::HighlightLevel::Strong,
	};

	/** @brief 取档位对应的颜色 */
	const double* ColorOf(Render::HighlightLevel level)
	{
		switch (level)
		{
		case Render::HighlightLevel::Soft:
			return SoftHighlightColor;
		case Render::HighlightLevel::Strong:
			return StrongHighlightColor;
		default:
			break;
		}

		return DefaultHighlightColor;
	}

	/** @brief 取拾取粒度对应的引擎选择模式 */
	IVtk_SelectionMode ToVtkSelectionMode(Render::PickMode mode)
	{
		switch (mode)
		{
		case Render::PickMode::Solid:
			return SM_Solid;
		case Render::PickMode::Face:
			return SM_Face;
		case Render::PickMode::Edge:
			return SM_Edge;
		case Render::PickMode::Vertex:
			return SM_Vertex;
		}

		return SM_None;
	}

	/** @brief 让拾取器只启用指定粒度 */
	void ConfigurePickerMode(IVtkTools_ShapePicker* picker, Render::PickMode mode)
	{
		picker->SetSelectionMode(SM_Shape, false);
		picker->SetSelectionMode(SM_Face, false);
		picker->SetSelectionMode(SM_Edge, false);
		picker->SetSelectionMode(SM_Vertex, false);
		picker->SetSelectionMode(SM_Solid, false);

		// 兜底的 SM_None 不能交给 SetSelectionMode(..., true)：引擎把未知模式当作
		// TopAbs_SHAPE 建选择图元，传进去仍会整形状可拾。保持全部关闭即可。
		const IVtk_SelectionMode target = ToVtkSelectionMode(mode);
		if (target == SM_None)
			return;

		picker->SetSelectionMode(target, true);
	}

	/** @brief 把渲染对象句柄转成引擎的顶层形状 id */
	IVtk_IdType ToVtkShapeId(Render::RenderHandle handle)
	{
		return static_cast<IVtk_IdType>(handle);
	}

	/** @brief 引擎的子形状标识转成对外的子形状标识 */
	Render::SubShapeId ToSubShapeId(IVtk_IdType id)
	{
		return static_cast<Render::SubShapeId>(id);
	}

	/** @brief 对外的子形状标识转回引擎的子形状标识 */
	IVtk_IdType ToVtkSubShapeId(Render::SubShapeId id)
	{
		return static_cast<IVtk_IdType>(id);
	}
}

class Renderer::Impl
{
public:
	Impl();

	/**
	 * @brief 子形状高亮层
	 *
	 * actor 保活整条管线，filter 留作修改筛选集合的入口。
	 */
	struct HighlightLayer
	{
		vtkSmartPointer<IVtkTools_SubPolyDataFilter> filter;
		vtkSmartPointer<vtkActor> actor;
	};

	/**
	 * @brief 一个可渲染对象：基础 actor 与按档位索引的高亮层
	 *
	 * 基础 actor 显示完整形状并参与拾取；高亮层只显示被高亮的子形状，不参与拾取。
	 * mapper、数据源与形状包装由引用计数保活，不必显式持有。
	 * 原始颜色在创建时记下，取消高亮时恢复成它自己原来的颜色。
	 */
	struct RenderObject
	{
		vtkSmartPointer<vtkActor> actor;
		double originalColor[3]{};
		std::map<HighlightLevel, HighlightLayer> highlightLayers;
	};

	/** @brief 按对象、按档位分组的子形状标识 */
	using SubShapeGroups = std::map<RenderHandle, std::map<HighlightLevel, NCollection_List<IVtk_IdType>>>;

	/**
	 * @brief 创建基础 actor 与各档位高亮层，并绑定拾取所需的形状来源
	 * @param shapeSource 形状数据源，同时作为高亮层的输入
	 */
	RenderObject CreateRenderObject(IVtkTools_ShapeDataSource* shapeSource);

	/** @brief 创建一个筛选集合为空的子形状高亮层 */
	HighlightLayer CreateHighlightLayer(IVtkTools_ShapeDataSource* shapeSource, HighlightLevel level);

	/**
	 * @brief 拾取屏幕坐标下的 actor
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 * @param mode 拾取粒度
	 * @return 命中的 actor；未命中为空。返回的指针不转移所有权
	 */
	vtkActor* PickActor(double displayX, double displayY, PickMode mode) const;

	/**
	 * @brief 按 actor 反查渲染对象表中的句柄
	 * @param actor 渲染对象的基础 actor
	 * @return actor 不在表中为空
	 */
	std::optional<RenderHandle> FindHandle(vtkActor* actor) const;

	/**
	 * @brief 取本次拾取命中的子形状标识
	 *
	 * 读的是上一次 Pick 留在拾取器里的结果，须紧接在 PickActor 之后调用。
	 *
	 * @param pickedActor 拾取命中的 actor
	 * @return 无子形状命中为空
	 */
	std::optional<SubShapeId> PickSubShape(vtkActor* pickedActor) const;

	/** @brief 所有对象恢复原始颜色，并清空全部高亮层的筛选集合 */
	void ResetHighlights();

	/** @brief 施加整体高亮：按表改对应 actor 的颜色 */
	void ApplyWholeHighlights(const std::map<RenderTarget, HighlightLevel>& levels);

	/** @brief 按对象、按档位收集高亮表里的子形状标识 */
	SubShapeGroups CollectSubShapeGroups(const std::map<RenderTarget, HighlightLevel>& levels) const;

	/** @brief 把子形状集合交给对应高亮层 */
	void ApplySubShapeHighlights(const SubShapeGroups& subShapeIds);

	vtkNew<vtkRenderer> renderer;
	std::map<RenderHandle, RenderObject> renderObjects;
	vtkNew<IVtkTools_ShapePicker> picker;

	RenderHandle nextHandle = 1;
};

Renderer::Impl::Impl()
{
	vtkMapper::SetResolveCoincidentTopologyToPolygonOffset();
	picker->SetRenderer(renderer);
}

Renderer::Impl::RenderObject Renderer::Impl::CreateRenderObject(IVtkTools_ShapeDataSource* shapeSource)
{
	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(shapeSource->GetOutputPort());

	vtkNew<vtkActor> actor;
	actor->SetMapper(mapper);
	renderer->AddActor(actor);

	// 拾取器靠 actor 的 information 对象找 OCCT 形状，不绑定就只有 polydata、拾取拿不到形状
	IVtkTools_ShapeObject::SetShapeSource(shapeSource, actor);

	RenderObject object;
	object.actor = actor;
	actor->GetProperty()->GetColor(object.originalColor);
	for (const HighlightLevel level : HighlightLevels)
	{
		object.highlightLayers.emplace(level, CreateHighlightLayer(shapeSource, level));
	}

	return object;
}

Renderer::Impl::HighlightLayer Renderer::Impl::CreateHighlightLayer(IVtkTools_ShapeDataSource* shapeSource, HighlightLevel level)
{
	HighlightLayer layer;
	layer.filter = vtkSmartPointer<IVtkTools_SubPolyDataFilter>::New();
	layer.filter->SetInputConnection(shapeSource->GetOutputPort());
	// 过滤开启且筛选集合为空：输出为空网格，actor 无需切换可见性
	layer.filter->SetDoFiltering(true);

	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(layer.filter->GetOutputPort());
	mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-1.0, -1.0);
	mapper->SetRelativeCoincidentTopologyLineOffsetParameters(-1.0, -1.0);
	mapper->SetRelativeCoincidentTopologyPointOffsetParameter(-1.0);

	layer.actor = vtkSmartPointer<vtkActor>::New();
	layer.actor->SetMapper(mapper);
	layer.actor->SetPickable(false);

	vtkProperty* property = layer.actor->GetProperty();
	const double* color = ColorOf(level);
	property->SetColor(color[0], color[1], color[2]);
	property->SetLineWidth(3.0f);
	property->SetPointSize(8.0f);
	property->RenderPointsAsSpheresOn();

	renderer->AddActor(layer.actor);

	return layer;
}

vtkActor* Renderer::Impl::PickActor(double displayX, double displayY, PickMode mode) const
{
	ConfigurePickerMode(picker, mode);

	// z 分量对拾取器无意义，传 0。
	if (picker->Pick(displayX, displayY, 0.0, renderer) == 0)
	{
		return nullptr;
	}

	vtkSmartPointer<vtkActorCollection> pickedActors = picker->GetPickedActors(false);

	if (pickedActors == nullptr || pickedActors->GetNumberOfItems() == 0)
	{
		return nullptr;
	}

	pickedActors->InitTraversal();
	return pickedActors->GetNextActor();
}

std::optional<RenderHandle> Renderer::Impl::FindHandle(vtkActor* actor) const
{
	// 线性扫 renderObjects 表反查句柄：拾取是一次点击，代价可接受，不另建映射表
	for (const auto& entry : renderObjects)
	{
		if (entry.second.actor.GetPointer() == actor)
			return entry.first;
	}

	return std::nullopt;
}

std::optional<SubShapeId> Renderer::Impl::PickSubShape(vtkActor* pickedActor) const
{
	const IVtkOCC_Shape::Handle shape = IVtkTools_ShapeObject::GetOccShape(pickedActor);
	if (shape.IsNull())
		return std::nullopt;

	// 用形状自己的顶层 id 查询，不把 RenderHandle 再转换一次
	const NCollection_List<IVtk_IdType> subShapeIds = picker->GetPickedSubShapesIds(shape->GetId(), false);
	if (subShapeIds.IsEmpty())
		return std::nullopt;

	return ToSubShapeId(subShapeIds.First());
}

void Renderer::Impl::ResetHighlights()
{
	for (auto& entry : renderObjects)
	{
		RenderObject& object = entry.second;
		const double* color = object.originalColor;
		object.actor->GetProperty()->SetColor(color[0], color[1], color[2]);

		for (auto& layer : object.highlightLayers)
		{
			layer.second.filter->Clear();
			layer.second.filter->Modified();
		}
	}
}

void Renderer::Impl::ApplyWholeHighlights(const std::map<RenderTarget, HighlightLevel>& levels)
{
	for (const auto& entry : levels)
	{
		if (entry.first.subShape.has_value())
			continue;

		const auto it = renderObjects.find(entry.first.handle);
		if (it == renderObjects.end())
			continue;

		const double* color = ColorOf(entry.second);
		it->second.actor->GetProperty()->SetColor(color[0], color[1], color[2]);
	}
}

Renderer::Impl::SubShapeGroups Renderer::Impl::CollectSubShapeGroups(const std::map<RenderTarget, HighlightLevel>& levels) const
{
	// 按对象、按档位收集子形状 id
	SubShapeGroups subShapeIds;

	for (const auto& entry : levels)
	{
		if (!entry.first.subShape.has_value())
			continue;

		if (renderObjects.find(entry.first.handle) == renderObjects.end())
			continue;

		const IVtk_IdType subShape = ToVtkSubShapeId(*entry.first.subShape);
		subShapeIds[entry.first.handle][entry.second].Append(subShape);
	}

	return subShapeIds;
}

void Renderer::Impl::ApplySubShapeHighlights(const SubShapeGroups& subShapeIds)
{
	for (const auto& objectEntry : subShapeIds)
	{
		const auto objectIt = renderObjects.find(objectEntry.first);
		if (objectIt == renderObjects.end())
			continue;

		for (const auto& levelEntry : objectEntry.second)
		{
			const auto layerIt = objectIt->second.highlightLayers.find(levelEntry.first);
			if (layerIt == objectIt->second.highlightLayers.end())
				continue;

			layerIt->second.filter->SetData(levelEntry.second);
			// IVtkTools_SubPolyDataFilter 的 SetData 不调用 Modified，不手动标脏会一直复用旧输出
			layerIt->second.filter->Modified();
		}
	}
}

Renderer::Renderer()
	: m_impl(std::make_unique<Impl>())
{
}

Renderer::~Renderer() = default;

RenderHandle Renderer::AddShape(const Geometry::Shape& shape)
{
	const TopoDS_Shape& occtShape = Geometry::ShapeAccess::GetOcctShape(shape);
	const IVtkOCC_Shape::Handle occShape = new IVtkOCC_Shape(occtShape);

	// VIS 要求每个 shape 有唯一 id，拾取算法靠它区分对象。
	// 不设置的话所有 shape 共用默认 id，拾取结果永远指向第一个。
	const RenderHandle handle = m_impl->nextHandle++;
	occShape->SetId(ToVtkShapeId(handle));

	vtkNew<IVtkTools_ShapeDataSource> shapeSource;
	shapeSource->SetShape(occShape);

	Impl::RenderObject object = m_impl->CreateRenderObject(shapeSource);
	m_impl->renderObjects.emplace(handle, std::move(object));

	return handle;
}

bool Renderer::RemoveObject(RenderHandle handle)
{
	const auto it = m_impl->renderObjects.find(handle);

	if (it == m_impl->renderObjects.end())
	{
		return false;
	}

	// 与 AddShape 成对注销，否则拾取器里会留下已移除 actor 的残条目
	m_impl->picker->RemoveSelectableActor(it->second.actor);
	m_impl->renderer->RemoveActor(it->second.actor);
	for (const auto& layer : it->second.highlightLayers)
	{
		m_impl->renderer->RemoveActor(layer.second.actor);
	}
	m_impl->renderObjects.erase(it);

	return true;
}

std::optional<RenderTarget> Renderer::Pick(double displayX, double displayY, PickMode mode) const
{
	vtkActor* pickedActor = m_impl->PickActor(displayX, displayY, mode);
	if (pickedActor == nullptr)
		return std::nullopt;

	const std::optional<RenderHandle> handle = m_impl->FindHandle(pickedActor);
	if (!handle.has_value())
		return std::nullopt;

	if (mode == PickMode::Solid)
	{
		// 复合体/复合实体里命中的可能是某个实体子形状，体模式仍以整个对象为目标
		return RenderTarget{ *handle, std::nullopt };
	}

	const std::optional<SubShapeId> subShape = m_impl->PickSubShape(pickedActor);
	return RenderTarget{ *handle, subShape };
}

void Renderer::SetHighlighted(const std::map<RenderTarget, HighlightLevel>& levels)
{
	// 先整体恢复默认外观，再对表内的目标高亮。
	// 一次调用写完所有对象，结构上不可能出现"高亮档位与传入表不一致"。
	m_impl->ResetHighlights();
	m_impl->ApplyWholeHighlights(levels);

	const Impl::SubShapeGroups subShapeGroups = m_impl->CollectSubShapeGroups(levels);
	m_impl->ApplySubShapeHighlights(subShapeGroups);
}

std::size_t Renderer::GetObjectCount() const
{
	return m_impl->renderObjects.size();
}

void Renderer::ResetCamera()
{
	m_impl->renderer->ResetCamera();
}

vtkRenderer* RendererAccess::GetVtkRenderer(const Renderer& renderer)
{
	return renderer.m_impl->renderer;
}

CADPRACTICE_RENDER_NAMESPACE_END
