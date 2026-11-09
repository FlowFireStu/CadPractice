#include "Business/Scene.h"

#include <vtkRenderer.h>

#include "Geometry/Shape.h"
#include "Geometry/ShapeFactory.h"
#include "Render/Renderer.h"

CADPRACTICE_BUSINESS_NAMESPACE_BEGIN

namespace
{
constexpr double BoxSize = 100.0;
}

class Scene::Impl
{
public:
	Render::Renderer renderer;
};

Scene::Scene()
	: pImpl(std::make_unique<Impl>())
{
	const Geometry::Shape box = Geometry::MakeBox(BoxSize, BoxSize, BoxSize);
	pImpl->renderer.SetShape(box.GetOcctShape());
}

Scene::~Scene() = default;

vtkRenderer* Scene::GetRenderer() const
{
	return pImpl->renderer.GetVtkRenderer();
}

CADPRACTICE_BUSINESS_NAMESPACE_END
