#include "SignalBridge.h"

#include "Core/AppSignals.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

SignalBridge::SignalBridge(Core::AppSignals& appSignals, QObject* parent)
	: QObject(parent)
	, m_appSignals(appSignals)
{
	m_entitiesId = m_appSignals.entitiesChanged.Connect([this] { emit entitiesChanged(); });
	m_selectionModeId = m_appSignals.selectionModeChanged.Connect([this] {emit selectionModeChanged(); });
	m_hoverId = m_appSignals.hoverChanged.Connect([this] { emit hoverChanged(); });
	m_selectionId = m_appSignals.selectionChanged.Connect([this] { emit selectionChanged(); });
	m_undoStateId = m_appSignals.undoStateChanged.Connect([this] { emit undoStateChanged(); });
}

SignalBridge::~SignalBridge()
{
	m_appSignals.entitiesChanged.Disconnect(m_entitiesId);
	m_appSignals.selectionModeChanged.Disconnect(m_selectionModeId);
	m_appSignals.hoverChanged.Disconnect(m_hoverId);
	m_appSignals.selectionChanged.Disconnect(m_selectionId);
	m_appSignals.undoStateChanged.Disconnect(m_undoStateId);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
