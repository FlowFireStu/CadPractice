#include "Business/Scene.h"

#include <utility>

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
	explicit Impl(Geometry::Shape&& madeShape)
		: box(std::move(madeShape))
	{
	}

public:
	Geometry::Shape box;
};

Scene::Scene(Render::Renderer& renderer)
	: pImpl(std::make_unique<Impl>(Geometry::MakeBox(BoxSize, BoxSize, BoxSize)))
{
	renderer.SetShape(pImpl->box);
}

Scene::~Scene() = default;

CADPRACTICE_BUSINESS_NAMESPACE_END
