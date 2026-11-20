#include "Core/Scene.h"

#include <cstdint>
#include <map>
#include <optional>
#include <utility>

#include "Geometry/Point.h"
#include "Geometry/Shape.h"
#include "Geometry/ShapeFactory.h"
#include "Render/RenderHandle.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

namespace
{
	/** @brief 默认长方体尺寸 */
	constexpr double DefaultBoxSize = 100.0;

	/** @brief 默认摆放间距，保证相邻实体不重叠 */
	constexpr double DefaultBoxSpacing = 150.0;

	/** @brief 每行摆放几个 */
	constexpr std::uint64_t BoxesPerRow = 3;

	/**
	 * @brief 按已有序号推算摆放位置
	 *
	 * 不访问任何对象状态，属于本实现文件的布局规则，因此放在匿名命名空间。
	 * 等将来允许用户指定位置时，由带位置参数的业务入口取代。
	 *
	 * @param ordinal 从 0 开始的序号
	 * @return 该序号对应的角点位置
	 */
	Geometry::Point LayoutOf(std::uint64_t ordinal)
	{
		const std::uint64_t column = ordinal % BoxesPerRow;
		const std::uint64_t row = ordinal / BoxesPerRow;

		return Geometry::Point{
			static_cast<double>(column) * DefaultBoxSpacing,
			static_cast<double>(row) * DefaultBoxSpacing,
			0.0
		};
	}
}

class Scene::Impl
{
public:
	explicit Impl(Render::Renderer& renderer);

	/**
	 * @brief 场景内的业务实体
	 *
	 * 形状按值持有：其内部是几何引擎的引用计数句柄，拷贝只增加一次计数，
	 * 不复制几何数据。场景是这些形状的权威持有者，寿命不依赖渲染侧。
	 *
	 * 身份与句柄分开：实体标识是容器的键，在实体存在期间恒在；handle
	 * 仅在"当前处于渲染状态"期间有值，卸载后清空，重新挂载时重新添加
	 * 并取得新句柄。
	 *
	 * 形状与句柄放在同一个结构里，因此两者不可能不同步——增删都在一次
	 * 容器操作中完成。
	 */
	struct Entity
	{
		Geometry::Shape shape;
		std::optional<Render::RenderHandle> handle;
	};

	Render::Renderer& renderer;
	std::map<EntityId, Entity> entities;
	std::uint64_t nextId = 1;
};

Scene::Impl::Impl(Render::Renderer& renderer)
	: renderer(renderer)
{
}

Scene::Scene(Render::Renderer& renderer)
	: pImpl(std::make_unique<Impl>(renderer))
{
}

Scene::~Scene() = default;

EntityId Scene::AddDefaultBox()
{
	const std::uint64_t ordinal = pImpl->nextId - 1;
	const EntityId id(pImpl->nextId++);

	const Geometry::Point corner = LayoutOf(ordinal);
	Geometry::Shape box = Geometry::MakeBox(corner, DefaultBoxSize, DefaultBoxSize, DefaultBoxSize);

	Impl::Entity entity{ std::move(box), std::nullopt };
	entity.handle = pImpl->renderer.AddShape(entity.shape);

	pImpl->entities.emplace(id, std::move(entity));

	return id;
}

bool Scene::RemoveEntity(EntityId id)
{
	const auto it = pImpl->entities.find(id);

	if (it == pImpl->entities.end())
	{
		return false;
	}

	if (it->second.handle.has_value())
	{
		pImpl->renderer.RemoveObject(*it->second.handle);
	}

	pImpl->entities.erase(it);

	return true;
}

void Scene::ClearEntities()
{
	// 只移除本场景登记过的对象：渲染器可能被多个场景共享，
	// 直接调用 ClearObjects 会误删别人的渲染对象。
	for (const auto& entry : pImpl->entities)
	{
		if (entry.second.handle.has_value())
		{
			pImpl->renderer.RemoveObject(*entry.second.handle);
		}
	}

	pImpl->entities.clear();
}

std::size_t Scene::GetEntityCount() const
{
	return pImpl->entities.size();
}

void Scene::FitView()
{
	pImpl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
