#include "Core/Commands.h"

#include <utility>
#include <vector>

#include "Core/Scene.h"
#include "Entity.h"
#include "Geometry/Shape.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

AddShapesCommand::AddShapesCommand(Scene& scene, std::vector<Geometry::Shape> shapes)
	: m_scene(scene)
	, m_shapes(std::move(shapes))
{
}

AddShapesCommand::~AddShapesCommand() = default;

bool AddShapesCommand::Execute()
{
	// 空列表等于什么都没做，不入栈；已执行过再执行会留下两批无人记录的实体
	if (m_shapes.empty() || !m_ids.empty() || !m_entities.empty())
		return false;

	m_ids = m_scene.AddShapes(m_shapes);

	return !m_ids.empty();
}

void AddShapesCommand::Undo()
{
	if (m_ids.empty())
		return;

	// 收回的实体自己持有，重做时按原标识放回：标识不因撤销重做而改变。
	// m_ids 保留，它是重做要用的原标识。
	m_entities = m_scene.TakeEntities(m_ids);
}

void AddShapesCommand::Redo()
{
	if (m_entities.empty())
		return;

	m_scene.ReplaceEntities(std::move(m_entities));
	m_entities.clear();
}

const std::vector<EntityId>& AddShapesCommand::GetEntityIds() const
{
	return m_ids;
}

RemoveEntitiesCommand::RemoveEntitiesCommand(Scene& scene, std::vector<EntityId> ids)
	: m_scene(scene)
	, m_ids(std::move(ids))
{
}

RemoveEntitiesCommand::~RemoveEntitiesCommand() = default;

bool RemoveEntitiesCommand::Execute()
{
	// 已经取走过实体时不再重复取：那会先销毁手里这批实体，它们再也放不回去。
	if (!m_entities.empty())
		return false;

	m_entities = m_scene.TakeEntities(m_ids);

	return !m_entities.empty();
}

void RemoveEntitiesCommand::Undo()
{
	if (m_entities.empty())
		return;

	m_scene.ReplaceEntities(std::move(m_entities));
	m_entities.clear();
}

void RemoveEntitiesCommand::Redo()
{
	Execute();
}

CADPRACTICE_CORE_NAMESPACE_END
