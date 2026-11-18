#include "Core/Scene.h"

#include <utility>

#include "Geometry/Shape.h"
#include "Geometry/ShapeFactory.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene::Impl
{
public:
	explicit Impl(Render::Renderer& renderer);

	Render::Renderer& renderer;
};

Scene::Scene(Render::Renderer& renderer)
	: pImpl(std::make_unique<Impl>(renderer))
{
}

Scene::Impl::Impl(Render::Renderer& renderer)
	: renderer(renderer)
{
}

Scene::~Scene() = default;

void Scene::CreateBox(double sizeX, double sizeY, double sizeZ)
{
	auto box = Geometry::MakeBox(sizeX, sizeY, sizeZ);
	pImpl->renderer.SetShape(box);
}

CADPRACTICE_CORE_NAMESPACE_END
