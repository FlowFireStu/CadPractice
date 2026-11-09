#include "Render/Renderer.h"

#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>

CADPRACTICE_RENDER_NAMESPACE_BEGIN

class Renderer::Impl
{
public:
	vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();
	vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
};

Renderer::Renderer()
	: pImpl(std::make_unique<Impl>())
{
}

Renderer::~Renderer() = default;

void Renderer::SetShape(const TopoDS_Shape& occtShape)
{
	const IVtkOCC_Shape::Handle occShape = new IVtkOCC_Shape(occtShape);

	vtkSmartPointer<IVtkTools_ShapeDataSource> shapeSource = vtkSmartPointer<IVtkTools_ShapeDataSource>::New();
	shapeSource->SetShape(occShape);

	vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper->SetInputConnection(shapeSource->GetOutputPort());

	pImpl->actor->SetMapper(mapper);
	pImpl->renderer->AddActor(pImpl->actor);
	pImpl->renderer->ResetCamera();
}

vtkRenderer* Renderer::GetVtkRenderer() const
{
	return pImpl->renderer;
}

CADPRACTICE_RENDER_NAMESPACE_END
