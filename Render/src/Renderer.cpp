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
	/**
	 * @brief 渲染对象表
	 *
	 * 只存 actor 就够了：转换链的其余环节由引用计数保活，不需要显式持有。
	 * - actor 持有 mapper：vtkActor::SetMapper 内部 Register，见 vtkSetGet.h
	 * - mapper 持有数据源：输入连接的执行体持有 producer 的智能指针
	 * - 数据源持有引擎形状包装：IVtkTools_ShapeDataSource 的 myOccShape 成员
	 */
	vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();
	std::map<RenderHandle, vtkSmartPointer<vtkActor>> actors;
	RenderHandle nextHandle = 1;
};

Renderer::Renderer()
	: pImpl(std::make_unique<Impl>())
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

	const RenderHandle handle = pImpl->nextHandle++;
	pImpl->actors.emplace(handle, actor);

	pImpl->renderer->AddActor(actor);

	return handle;
}

bool Renderer::RemoveObject(RenderHandle handle)
{
	const auto it = pImpl->actors.find(handle);

	if (it == pImpl->actors.end())
	{
		return false;
	}

	pImpl->renderer->RemoveActor(it->second);
	pImpl->actors.erase(it);

	return true;
}

void Renderer::ClearObjects()
{
	for (const auto& entry : pImpl->actors)
	{
		pImpl->renderer->RemoveActor(entry.second);
	}

	pImpl->actors.clear();
}

void Renderer::ResetCamera()
{
	pImpl->renderer->ResetCamera();
}

vtkRenderer* RendererAccess::GetVtkRenderer(const Renderer& renderer)
{
	return renderer.pImpl->renderer;
}

CADPRACTICE_RENDER_NAMESPACE_END
