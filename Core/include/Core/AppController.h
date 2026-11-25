/*********************************************************************
 * @file AppController.h
 * @brief 应用组装根，持有渲染器与场景
 *********************************************************************/
#pragma once

#include <memory>

#include "Core/CoreModule.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene;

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

	Scene& GetScene();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
