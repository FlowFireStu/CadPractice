#include "Core/Scene.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "Geometry/Shape.h"
#include "Geometry/ShapeFactory.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene::Impl
{
public:
	/**
	 * @brief 场景内的业务对象
	 *
	 * 形状按值持有：其内部是几何引擎的引用计数句柄，拷贝只增加一次计数，
	 * 不复制几何数据。场景是这些形状的权威持有者，寿命不依赖渲染侧。
	 *
	 * 这里刻意不保存指向形状的引用或指针——容器扩容会让它们失效。
	 */
	struct Item
	{
		ItemId id;
		Geometry::Shape shape;

		// 第二步在此处补渲染句柄字段（仅在"当前处于渲染状态"期间有值）。
		// 身份与句柄必须分开：标识恒在，句柄随挂载与否出现或消失。
	};

	explicit Impl(Render::Renderer& renderer);

	Render::Renderer& renderer;
	std::vector<Item> items;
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

ItemId Scene::AddBox(double sizeX, double sizeY, double sizeZ)
{
	Geometry::Shape box = Geometry::MakeBox(sizeX, sizeY, sizeZ);

	const ItemId id(pImpl->nextId++);
	pImpl->items.push_back(Impl::Item{ id, std::move(box) });

	// 当前渲染器只有一个渲染对象，多次设置是覆盖而非新增。
	// 多渲染对象落地后，这里改为取回句柄并记入业务对象。
	pImpl->renderer.SetShape(pImpl->items.back().shape);

	return id;
}

bool Scene::RemoveItem(ItemId id)
{
	const auto it = std::find_if(pImpl->items.begin(), pImpl->items.end(),
		[&id](const Impl::Item& item) { return item.id == id; });

	if (it == pImpl->items.end())
	{
		return false;
	}

	pImpl->items.erase(it);
	return true;
}

void Scene::ClearItems()
{
	pImpl->items.clear();
}

std::size_t Scene::GetItemCount() const
{
	return pImpl->items.size();
}

bool Scene::ContainsItem(ItemId id) const
{
	return std::any_of(pImpl->items.begin(), pImpl->items.end(),
		[&id](const Impl::Item& item) { return item.id == id; });
}

CADPRACTICE_CORE_NAMESPACE_END
