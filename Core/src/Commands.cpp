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
	if (m_shapes.empty())
		return false;

	m_ids = m_scene.AddShapes(m_shapes);

	if (m_ids.empty())
		return false;

	m_shapes.clear();

	return true;
}

void AddShapesCommand::Undo()
{
	if (!m_entities.empty())
		return;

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

ReplaceEntitiesCommand::ReplaceEntitiesCommand(Scene& scene, std::map<EntityId, std::unique_ptr<Entity>> entities)
	: m_scene(scene)
	, m_newEntities(std::move(entities))
{
}

ReplaceEntitiesCommand::~ReplaceEntitiesCommand() = default;

bool ReplaceEntitiesCommand::Execute()
{
	// 只替换场景里确实存在的实体；不存在的标识跳过，避免凭空插入
	for (auto it = m_newEntities.begin(); it != m_newEntities.end();)
	{
		if (m_scene.GetEntity(it->first) == nullptr)
		{
			it = m_newEntities.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (m_newEntities.empty())
		return false;

	m_oldEntities = m_scene.ReplaceEntities(std::move(m_newEntities));
	m_newEntities.clear();
	return !m_oldEntities.empty();
}

void ReplaceEntitiesCommand::Undo()
{
	if (m_oldEntities.empty())
		return;

	m_newEntities = m_scene.ReplaceEntities(std::move(m_oldEntities));
	m_oldEntities.clear();
}

void ReplaceEntitiesCommand::Redo()
{
	if (m_newEntities.empty())
		return;

	m_oldEntities = m_scene.ReplaceEntities(std::move(m_newEntities));
	m_newEntities.clear();
}

CADPRACTICE_CORE_NAMESPACE_END
