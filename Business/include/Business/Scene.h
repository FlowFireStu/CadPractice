/*********************************************************************
 * @file Scene.h
 * @brief 业务层场景，串联几何生成与渲染
 *********************************************************************/
#pragma once

#include <memory>

#include "Business/BusinessModule.h"

class vtkRenderer;

CADPRACTICE_BUSINESS_NAMESPACE_BEGIN

/** @brief 场景，构造时即完成几何生成与渲染准备 */
class CADPRACTICE_BUSINESS_API Scene
{
public:
	Scene();
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	/**
	 * @brief 取场景的 vtkRenderer
	 * @return vtkRenderer 指针，所有权归本对象
	 */
	vtkRenderer* GetRenderer() const;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_BUSINESS_NAMESPACE_END
