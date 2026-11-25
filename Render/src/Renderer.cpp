#include "Render/Renderer.h"

#include <cstdint>
#include <map>

#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>

#include "Geometry/detail/OcctShapeAccess.h"
#include "Render/detail/VtkRendererAccess.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

class Renderer::Impl
{
public:
	vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();

	/** @brief 只存 actor：mapper、数据源与形状包装由引用计数保活 */
	std::map<RenderHandle, vtkSmartPointer<vtkActor>> actors;

	RenderHandle nextHandle = 1;
};

Renderer::Renderer()
	: m_impl(std::make_unique<Impl>())
{
}

Renderer::~Renderer() = default;

RenderHandle Renderer::AddShape(const Geometry::Shape& shape)
{
	const TopoDS_Shape& occtShape = Geometry::ShapeAccess::GetOcctShape(shape);
	const IVtkOCC_Shape::Handle occShape = new IVtkOCC_Shape(occtShape);

	vtkSmartPointer<IVtkTools_ShapeDataSource> shapeSource = vtkSmartPointer<IVtkTools_ShapeDataSource>::New();
	shapeSource->SetShape(occShape);

	vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper->SetInputConnection(shapeSource->GetOutputPort());

	vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
	actor->SetMapper(mapper);

	const RenderHandle handle = m_impl->nextHandle++;
	m_impl->actors.emplace(handle, actor);

	m_impl->renderer->AddActor(actor);

	return handle;
}

bool Renderer::RemoveObject(RenderHandle handle)
{
	const auto it = m_impl->actors.find(handle);

	if (it == m_impl->actors.end())
	{
		return false;
	}

	m_impl->renderer->RemoveActor(it->second);
	m_impl->actors.erase(it);

	return true;
}

void Renderer::ClearObjects()
{
	for (const auto& entry : m_impl->actors)
	{
		m_impl->renderer->RemoveActor(entry.second);
	}

	m_impl->actors.clear();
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
