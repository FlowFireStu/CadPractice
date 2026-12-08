/*********************************************************************
 * @file AppController.h
 * @brief 应用组装根，持有渲染器与业务对象
 *********************************************************************/
#pragma once

#include <memory>

#include "Core/CoreModule.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppSignals;
class Scene;
class SceneEditor;

/** @brief 应用组装根，持有并装配业务层与渲染层对象 */
class CADPRACTICE_CORE_API AppController
{
public:
	AppController();
	~AppController();

	AppController(const AppController&) = delete;
	AppController& operator=(const AppController&) = delete;

	/** @brief 取渲染器，供窗口层接入渲染视图 */
	const Render::Renderer& GetRenderer() const;

	/**
	 * @brief 取场景编辑器，窗口层的唯一业务入口
	 *
	 * 场景本身不对外暴露：上层因此无法绕过业务层直接改场景或编辑历史。
	 */
	SceneEditor& GetSceneEditor();

	/** @brief 取业务信号，供上层订阅，寿命与组装根一致 */
	AppSignals& GetSignals();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
