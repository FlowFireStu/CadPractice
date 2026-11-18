#include "Core/AppController.h"

#include "Core/Scene.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	Render::Renderer renderer;
	Scene scene{ renderer };
};

AppController::AppController()
	: pImpl(std::make_unique<Impl>())
{
}

AppController::~AppController() = default;

const Render::Renderer& AppController::GetRenderer() const
{
	return pImpl->renderer;
}

Scene& AppController::GetScene()
{
	return pImpl->scene;
}

CADPRACTICE_CORE_NAMESPACE_END
