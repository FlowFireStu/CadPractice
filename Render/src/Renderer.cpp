#include "Render/Renderer.h"

#include <cstdint>
#include <map>

#include <vtkActor.h>
#include <vtkActorCollection.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>
#include <IVtkTools_ShapeObject.hxx>
#include <IVtkTools_ShapePicker.hxx>
#include <IVtk_Types.hxx>

#include "Geometry/detail/OcctShapeAccess.h"
#include "Render/detail/VtkRendererAccess.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

namespace
{
	/** @brief 选中态的高亮色 */
	constexpr double HighlightColor[3]{ 1.0, 0.2, 0.2 };
}

class Renderer::Impl
{
public:
	Impl();

	/**
	 * @brief 一个可渲染对象：actor 与它的原始颜色
	 *
	 * mapper、数据源与形状包装由引用计数保活，不必显式持有。
	 * 原始颜色在创建时记下，取消高亮时恢复成它自己原来的颜色。
	 */
	struct RenderObject
	{
		vtkSmartPointer<vtkActor> actor;
		double originalColor[3]{};
	};

	vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();

	std::map<RenderHandle, RenderObject> renderObjects;

	/** @brief 拾取器，内部另有一份 actor 映射，与 renderObjects 表在 AddShape / RemoveObject 里成对维护 */
	vtkSmartPointer<IVtkTools_ShapePicker> picker = vtkSmartPointer<IVtkTools_ShapePicker>::New();

	RenderHandle nextHandle = 1;
};

Renderer::Impl::Impl()
{
	picker->SetRenderer(renderer);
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
	m_impl->renderObjects.erase(it);

	return true;
}

std::optional<RenderHandle> Renderer::Pick(double displayX, double displayY) const
{
	// 坐标直接来自窗口系统的 interactor，已是引擎要求的 display 坐标（左下角原点）。
	// 这里不再翻转——翻转由窗口集成层在递送事件时完成，重复翻转会让位置上下镜像。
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
	for (const auto& entry : m_impl->renderObjects)
	{
		if (entry.second.actor.GetPointer() == pickedActor)
		{
			return entry.first;
		}
	}

	return std::nullopt;
}

void Renderer::SetHighlighted(const std::vector<RenderHandle>& handles)
{
	// 先整体恢复默认外观，再对集合内的对象高亮。
	// 一次调用写完所有对象，结构上不可能出现"高亮集合与传入集合不一致"。
	for (auto& entry : m_impl->renderObjects)
	{
		const double* color = entry.second.originalColor;
		entry.second.actor->GetProperty()->SetColor(color[0], color[1], color[2]);
	}

	for (const RenderHandle handle : handles)
	{
		const auto it = m_impl->renderObjects.find(handle);
		if (it == m_impl->renderObjects.end())
			continue;

		it->second.actor->GetProperty()->SetColor(HighlightColor[0], HighlightColor[1], HighlightColor[2]);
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
