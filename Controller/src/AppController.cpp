#include "Controller/AppController.h"

#include "Business/Scene.h"
#include "Render/Renderer.h"

CADPRACTICE_CONTROLLER_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	Render::Renderer renderer;
	Business::Scene scene{ renderer };
};

AppController::AppController()
	: pImpl(std::make_unique<Impl>())
{
}

AppController::~AppController() = default;

const Render::Renderer* AppController::GetRenderer() const
{
	return &pImpl->renderer;
}

CADPRACTICE_CONTROLLER_NAMESPACE_END
