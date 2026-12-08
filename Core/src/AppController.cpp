#include "Core/AppController.h"

#include "Core/AppSignals.h"
#include "Core/Scene.h"
#include "Core/SceneEditor.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppController::Impl
{
public:
	Render::Renderer renderer;

	/** @brief 信号先于场景构造，晚于场景析构 */
	AppSignals appSignals;

	Scene scene{ renderer, appSignals };

	/** @brief 声明在 scene 之后：析构时编辑器先死，它持有的历史先于实体表销毁 */
	SceneEditor sceneEditor{ scene, appSignals };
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

SceneEditor& AppController::GetSceneEditor()
{
	return m_impl->sceneEditor;
}

AppSignals& AppController::GetSignals()
{
	return m_impl->appSignals;
}

CADPRACTICE_CORE_NAMESPACE_END
