#include "Core/AppController.h"

#include "Core/Scene.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	/** @brief 先声明后析构：场景只持有渲染器的引用 */
	Render::Renderer renderer;

	Scene scene{ renderer };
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

CADPRACTICE_CORE_NAMESPACE_END
