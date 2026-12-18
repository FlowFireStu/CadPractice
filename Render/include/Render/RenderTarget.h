/*********************************************************************
 * @file RenderTarget.h
 * @brief 渲染目标：一个渲染对象整体或它的某个子形状
 *********************************************************************/
#pragma once

#include <optional>

#include "Render/RenderHandle.h"
#include "Render/RenderModule.h"
#include "Render/SubShapeId.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/**
 * @brief 渲染目标
 *
 * subShape 为空表示整个渲染对象，有值表示该对象上的一个子形状。
 */
struct RenderTarget
{
	RenderHandle handle = 0;            //!< 渲染对象句柄
	std::optional<SubShapeId> subShape; //!< 子形状标识；空 = 整个对象

	bool operator==(const RenderTarget& other) const
	{
		return handle == other.handle && subShape == other.subShape;
	}

	bool operator<(const RenderTarget& other) const
	{
		if (handle != other.handle)
			return handle < other.handle;

		return subShape < other.subShape;
	}
};

CADPRACTICE_RENDER_NAMESPACE_END
