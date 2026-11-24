#include "Core/AppController.h"

#include "Core/Scene.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	/** @brief 渲染器，先声明后析构：场景只持有它的引用 */
	Render::Renderer renderer;

	/** @brief 场景，持有实体与命令栈 */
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
