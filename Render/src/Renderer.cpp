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
			return SM_Shape;
		case Render::PickMode::Face:
			return SM_Face;
		case Render::PickMode::Edge:
			return SM_Edge;
		case Render::PickMode::Vertex:
			return SM_Vertex;
		}

		return SM_Shape;
	}

	/** @brief 让拾取器只启用指定粒度 */
	void ConfigurePickerMode(IVtkTools_ShapePicker* picker, Render::PickMode mode)
	{
		picker->SetSelectionMode(SM_Shape, false);
		picker->SetSelectionMode(SM_Face, false);
		picker->SetSelectionMode(SM_Edge, false);
		picker->SetSelectionMode(SM_Vertex, false);
		picker->SetSelectionMode(ToVtkSelectionMode(mode), true);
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

	/** @brief 创建一个默认隐藏的子形状高亮层 */
	HighlightLayer CreateHighlightLayer(IVtkTools_ShapeDataSource* shapeSource, HighlightLevel level);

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

Renderer::Impl::HighlightLayer Renderer::Impl::CreateHighlightLayer(IVtkTools_ShapeDataSource* shapeSource, HighlightLevel level)
{
	HighlightLayer layer;
	layer.filter = vtkSmartPointer<IVtkTools_SubPolyDataFilter>::New();
	layer.filter->SetInputConnection(shapeSource->GetOutputPort());
	layer.filter->SetDoFiltering(true);

	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(layer.filter->GetOutputPort());
	mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-1.0, -1.0);
	mapper->SetRelativeCoincidentTopologyLineOffsetParameters(-1.0, -1.0);
	mapper->SetRelativeCoincidentTopologyPointOffsetParameter(-1.0);

	layer.actor = vtkSmartPointer<vtkActor>::New();
	layer.actor->SetMapper(mapper);
	layer.actor->SetPickable(false);
	layer.actor->VisibilityOff();

	vtkProperty* property = layer.actor->GetProperty();
	const double* color = ColorOf(level);
	property->SetColor(color[0], color[1], color[2]);
	property->SetLineWidth(3.0f);
	property->SetPointSize(8.0f);
	property->RenderPointsAsSpheresOn();

	renderer->AddActor(layer.actor);

	return layer;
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

	vtkNew<IVtkTools_ShapeDataSource> shapeSource;
	shapeSource->SetShape(occShape);

	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(shapeSource->GetOutputPort());

	vtkNew<vtkActor> actor;
	actor->SetMapper(mapper);

	m_impl->renderer->AddActor(actor);

	// 拾取器靠 actor 的 information 对象找 OCCT 形状，不绑定就只有 polydata、拾取拿不到形状
	IVtkTools_ShapeObject::SetShapeSource(shapeSource, actor);
	m_impl->picker->SetSelectionMode(actor, SM_Shape, true);

	// VIS 要求每个 shape 有唯一 id，拾取算法靠它区分对象。
	// 不设置的话所有 shape 共用默认 id，拾取结果永远指向第一个。
	const RenderHandle handle = m_impl->nextHandle++;
	occShape->SetId(handle);

	Impl::RenderObject object;
	object.actor = actor;
	actor->GetProperty()->GetColor(object.originalColor);
	for (const HighlightLevel level : HighlightLevels)
	{
		object.highlightLayers.emplace(level, m_impl->CreateHighlightLayer(shapeSource, level));
	}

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
	ConfigurePickerMode(m_impl->picker, mode);

	// z 分量对拾取器无意义，传 0。
	if (m_impl->picker->Pick(displayX, displayY, 0.0, m_impl->renderer) == 0)
	{
		return std::nullopt;
	}

	vtkSmartPointer<vtkActorCollection> pickedActors = m_impl->picker->GetPickedActors(false);

	if (pickedActors == nullptr || pickedActors->GetNumberOfItems() == 0)
	{
		return std::nullopt;
	}

	pickedActors->InitTraversal();
	vtkActor* pickedActor = pickedActors->GetNextActor();

	if (pickedActor == nullptr)
	{
		return std::nullopt;
	}

	// 线性扫 renderObjects 表反查句柄：拾取是一次点击，代价可接受，不另建映射表
	RenderHandle handle = 0;
	for (const auto& entry : m_impl->renderObjects)
	{
		if (entry.second.actor.GetPointer() == pickedActor)
		{
			handle = entry.first;
			break;
		}
	}

	if (handle == 0)
		return std::nullopt;

	if (mode == PickMode::Solid)
		return RenderTarget{ handle, std::nullopt };

	const NCollection_List<IVtk_IdType> subShapeIds = m_impl->picker->GetPickedSubShapesIds(static_cast<IVtk_IdType>(handle), false);
	if (subShapeIds.IsEmpty())
		return std::nullopt;

	return RenderTarget{ handle, static_cast<SubShapeId>(subShapeIds.First()) };
}

void Renderer::SetHighlighted(const std::map<RenderTarget, HighlightLevel>& levels)
{
	// 先整体恢复默认外观，再对表内的目标高亮。
	// 一次调用写完所有对象，结构上不可能出现"高亮档位与传入表不一致"。
	for (auto& entry : m_impl->renderObjects)
	{
		Impl::RenderObject& object = entry.second;
		const double* color = object.originalColor;
		object.actor->GetProperty()->SetColor(color[0], color[1], color[2]);

		for (auto& layer : object.highlightLayers)
		{
			layer.second.actor->VisibilityOff();
			layer.second.filter->Clear();
			layer.second.filter->Modified();
		}
	}

	// 按对象、按档位收集子形状 id
	std::map<RenderHandle, std::map<HighlightLevel, NCollection_List<IVtk_IdType>>> subShapeIds;

	for (const auto& entry : levels)
	{
		const auto it = m_impl->renderObjects.find(entry.first.handle);
		if (it == m_impl->renderObjects.end())
			continue;

		if (!entry.first.subShape.has_value())
		{
			const double* color = ColorOf(entry.second);
			it->second.actor->GetProperty()->SetColor(color[0], color[1], color[2]);
			continue;
		}

		const IVtk_IdType subShape = static_cast<IVtk_IdType>(*entry.first.subShape);
		subShapeIds[entry.first.handle][entry.second].Append(subShape);
	}

	for (const auto& objectEntry : subShapeIds)
	{
		const auto objectIt = m_impl->renderObjects.find(objectEntry.first);
		if (objectIt == m_impl->renderObjects.end())
			continue;

		for (const auto& levelEntry : objectEntry.second)
		{
			const auto layerIt = objectIt->second.highlightLayers.find(levelEntry.first);
			if (layerIt == objectIt->second.highlightLayers.end())
				continue;

			layerIt->second.filter->SetData(levelEntry.second);
			// IVtkTools_SubPolyDataFilter 的 SetData 不调用 Modified，不手动标脏会一直复用旧输出
			layerIt->second.filter->Modified();
			layerIt->second.actor->VisibilityOn();
		}
	}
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
