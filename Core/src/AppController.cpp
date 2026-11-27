#include "Core/AppController.h"

#include "Core/AppSignals.h"
#include "Core/Scene.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	Render::Renderer renderer;

	/** @brief 信号先于场景构造，晚于场景析构 */
	AppSignals appSignals;

	Scene scene{ renderer, appSignals };
};

AppController::AppController()
	: m_impl(std::make_unique<Impl>())
{
}

AppController::~AppController() = default;

const Render::Renderer& AppController::GetRenderer() const
{
	return m_impl->renderer;
}

Scene& AppController::GetScene()
{
	return m_impl->scene;
}

AppSignals& AppController::GetSignals()
{
	return m_impl->appSignals;
}

CADPRACTICE_CORE_NAMESPACE_END
