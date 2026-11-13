/*********************************************************************
 * @file Scene.h
 * @brief 业务层场景，负责生成几何并驱动渲染，但不认识渲染引擎
 *********************************************************************/
#pragma once

#include <memory>

#include "Business/BusinessModule.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_BUSINESS_NAMESPACE_BEGIN

/** @brief 场景，构造时生成几何并交给渲染器 */
class CADPRACTICE_BUSINESS_API Scene
{
public:
	/**
	 * @brief 构造场景
	 * @param renderer 由上层装配好的渲染器，场景只使用不拥有
	 */
	explicit Scene(Render::Renderer& renderer);
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_BUSINESS_NAMESPACE_END
