/*********************************************************************
 * @file SceneEditor.h
 * @brief 场景业务层，窗口层与底层之间的唯一桥梁
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Core/CoreModule.h"
#include "Core/Editor.h"
#include "Core/EntityId.h"
#include "Core/EntitySummary.h"

namespace Geometry
{
class Shape;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppSignals;
class Scene;

/** @brief 文件导入的结果 */
enum class ImportStatus
{
	Success,           //!< 导入成功，形状已入场景
	FileNotFound,      //!< 文件不存在或不可读
	UnsupportedFormat, //!< 扩展名不在支持范围内
	ParseFailed        //!< 解析失败，或文件里没有可用的形状
};

/**
 * @brief 场景业务层：窗口层与底层之间的唯一桥梁
 *
 * 业务动作在这里决定"造什么、多大、摆在哪"，再交给命令执行；
 * 交互与查询不产生历史，直接转给场景。
 *
 * 不持有场景所有权，只使用不拥有。上层因此无法绕过本类直接改场景或历史。
 */
class CADPRACTICE_CORE_API SceneEditor : public Editor
{
public:
	/**
	 * @brief 构造编辑器
	 * @param scene 目标场景，本对象只使用不拥有
	 * @param appSignals 业务信号，本对象只使用不拥有
	 */
	SceneEditor(Scene& scene, AppSignals& appSignals);
	~SceneEditor() override;

	// ---- 业务动作：产生命令，可撤销 ----

	/**
	 * @brief 添加一个长方体
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddBox();

	/**
	 * @brief 添加一个圆柱
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddCylinder();

	/**
	 * @brief 添加一个球
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddSphere();

	/**
	 * @brief 添加一条线段
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddLine();

	/**
	 * @brief 添加一个矩形
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddRectangle();

	/**
	 * @brief 从文件导入形状
	 *
	 * @param path 文件路径
	 * @return 导入结果
	 */
	ImportStatus ImportShapes(const std::string& path);

	/** @brief 删除当前选中的全部实体 */
	void RemoveSelected();

	/** @brief 删除全部实体 */
	void RemoveAll();

	// ---- 交互与取景：不进撤销历史 ----

	/**
	 * @brief 按屏幕坐标选中实体，累加到已有选中项
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void SelectAt(double displayX, double displayY);

	/** @brief 清除选择 */
	void CancelSelection();

	/** @brief 让相机适配当前全部可见实体 */
	void FitView();

	// ---- 查询 ----

	/** @brief 取当前实体数量 */
	std::size_t GetEntityCount() const;

	/** @brief 取当前选中实体的摘要，未选中为空 */
	std::vector<EntitySummary> GetSelectedEntities() const;

	// ---- 能力查询 ----

	/** @brief 取支持读入的扩展名，供文件对话框拼过滤器 */
	static std::vector<std::string> SupportedExtensions();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
