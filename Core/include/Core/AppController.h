/*********************************************************************
 * @file AppController.h
 * @brief 应用组装根，负责在各模块之间传递对象，不承载业务逻辑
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

/** @brief 应用控制器，持有并装配业务层与渲染层对象 */
class CADPRACTICE_CORE_API AppController
{
public:
	AppController();
	~AppController();

	AppController(const AppController&) = delete;
	AppController& operator=(const AppController&) = delete;

	/**
	 * @brief 取渲染器，供窗口层接入渲染视图
	 * @return 渲染器指针，所有权归本对象
	 */
	const Render::Renderer& GetRenderer() const;

	Scene& GetScene();

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_CORE_NAMESPACE_END
