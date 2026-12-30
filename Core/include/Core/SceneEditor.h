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
#include "Core/GeometryData.h"
#include "Core/SelectionMode.h"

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
	ParseFailed,       //!< 解析失败，或文件里没有可用的形状
	ApplyFailed        //!< 形状已读出，但未能加入场景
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
	 * @brief 按用户给定的摆放与尺寸添加一个长方体
	 * @param anchor 最小角点
	 * @param size 沿三轴的尺寸
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddBox(const Point3D& anchor, const Size3D& size);

	/**
	 * @brief 按用户给定的摆放与尺寸添加一个圆柱
	 * @param anchor 底面圆心
	 * @param radius 底面半径
	 * @param height 高度，轴向沿世界 Z 轴
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddCylinder(const Point3D& anchor, double radius, double height);

	/**
	 * @brief 按用户给定的球心与半径添加一个球
	 * @param center 球心
	 * @param radius 半径
	 * @return 新实体标识；形状构造失败时为空标识（0）
	 */
	EntityId AddSphere(const Point3D& center, double radius);

	/**
	 * @brief 按用户给定的两点添加一条线段
	 * @param from 起点
	 * @param to 终点
	 * @return 新实体标识；两点重合时为空标识（0）
	 */
	EntityId AddLine(const Point3D& from, const Point3D& to);

	/**
	 * @brief 按用户给定的角点与尺寸添加一个矩形面
	 * @param anchor 最小角点
	 * @param sizeX 沿 X 轴的尺寸
	 * @param sizeY 沿 Y 轴的尺寸
	 * @return 新实体标识；矩形位于角点处的世界 XY 平面内，参数退化时为空标识（0）
	 */
	EntityId AddRectangle(const Point3D& anchor, double sizeX, double sizeY);

	/**
	 * @brief 从文件导入形状
	 *
	 * @param path 文件路径
	 * @return 导入结果
	 */
	ImportStatus ImportShapes(const std::string& path);

	/**
	 * @brief 把一组目标实体求并，结果加入场景并替换目标实体
	 *
	 * 目标至少两个，不存在的标识忽略；结果为空时不做任何变更。
	 * 输入目标全部移除。
	 *
	 * @param targetIds 目标实体标识
	 * @return 结果是否已加入场景
	 */
	bool FuseEntities(const std::vector<EntityId>& targetIds);

	/**
	 * @brief 从目标实体中减去工具实体，结果加入场景
	 *
	 * 目标与工具各至少一个，同一标识不得同时出现在两组；结果为空时不做任何变更。
	 * 目标实体总是移除；工具按 keepTools 决定是否保留。
	 *
	 * @param targetIds 目标实体标识
	 * @param toolIds 工具实体标识
	 * @param keepTools 是否保留工具实体
	 * @return 结果是否已加入场景
	 */
	bool CutEntities(const std::vector<EntityId>& targetIds, const std::vector<EntityId>& toolIds, bool keepTools);

	/**
	 * @brief 求目标实体与工具实体的公共部分，结果加入场景
	 *
	 * 目标与工具各至少一个，同一标识不得同时出现在两组；结果为空时不做任何变更。
	 * 目标与工具按 keepTargets / keepTools 决定是否保留。
	 *
	 * @param targetIds 目标实体标识
	 * @param toolIds 工具实体标识
	 * @param keepTargets 是否保留目标实体
	 * @param keepTools 是否保留工具实体
	 * @return 结果是否已加入场景
	 */
	bool CommonEntities(const std::vector<EntityId>& targetIds, const std::vector<EntityId>& toolIds, bool keepTargets, bool keepTools);

	/** @brief 删除当前以整个实体为目标选中的实体；仅选中了子形状的实体跳过 */
	void RemoveSelected();

	/** @brief 删除全部实体 */
	void RemoveAll();

	/**
	 * @brief 按标识将一批实体按世界坐标增量平移
	 * @param ids 实体标识，不存在的忽略
	 * @param delta 世界坐标位移
	 */
	void TranslateEntities(const std::vector<EntityId>& ids, const Vector3D& delta);

	/**
	 * @brief 按标识将一批实体绕任意轴旋转
	 * @param ids 实体标识，不存在的忽略
	 * @param rotation 旋转参数，角度单位为弧度
	 */
	void RotateEntities(const std::vector<EntityId>& ids, const Rotation3D& rotation);

	/**
	 * @brief 按标识将一批实体关于平面镜像
	 * @param ids 实体标识，不存在的忽略
	 * @param plane 镜像平面，由平面上一点与法向定义
	 */
	void MirrorEntities(const std::vector<EntityId>& ids, const Plane3D& plane);

	// ---- 交互与取景：不进撤销历史 ----

	/**
	 * @brief 设置选择模式，切换时只清空悬停，保留已选中的目标
	 * @param mode 选择模式，None 表示不响应选择
	 */
	void SetSelectionMode(SelectionMode mode);

	/** @brief 取当前选择模式 */
	SelectionMode GetSelectionMode() const;

	/**
	 * @brief 按屏幕坐标更新悬停目标
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void HoverAt(double displayX, double displayY);

	/** @brief 清除悬停目标 */
	void ClearHover();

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
	void ClearSelection();

	/** @brief 让相机适配当前全部可见实体 */
	void FitView();

	// ---- 查询 ----

	/** @brief 取当前实体数量 */
	std::size_t GetEntityCount() const;

	/**
	 * @brief 取当前以整个实体为目标选中的实体摘要，未选中为空
	 *
	 * 只选中了子形状的实体不计入；与 GetSelectedEntityIds 是同一集合，附带类型名。
	 */
	std::vector<EntitySummary> GetSelectedEntitySummaries() const;

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
