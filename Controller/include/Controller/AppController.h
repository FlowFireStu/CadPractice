/*********************************************************************
 * @file AppController.h
 * @brief 应用组装根，负责在各模块之间传递对象，不承载业务逻辑
 *********************************************************************/
#pragma once

#include <memory>

#include "Controller/ControllerModule.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CONTROLLER_NAMESPACE_BEGIN

/** @brief 应用控制器，持有并装配业务层与渲染层对象 */
class CADPRACTICE_CONTROLLER_API AppController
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
	const Render::Renderer* GetRenderer() const;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_CONTROLLER_NAMESPACE_END
