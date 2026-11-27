#include "SignalBridge.h"

#include "Core/AppSignals.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

SignalBridge::SignalBridge(Core::AppSignals& appSignals, QObject* parent)
	: QObject(parent)
	, m_appSignals(appSignals)
{
	m_entityCountId = m_appSignals.entityCountChanged.Connect([this] { emit entityCountChanged(); });
	m_selectionId = m_appSignals.selectionChanged.Connect([this] { emit selectionChanged(); });
	m_undoStateId = m_appSignals.undoStateChanged.Connect([this] { emit undoStateChanged(); });
}

SignalBridge::~SignalBridge()
{
	m_appSignals.entityCountChanged.Disconnect(m_entityCountId);
	m_appSignals.selectionChanged.Disconnect(m_selectionId);
	m_appSignals.undoStateChanged.Disconnect(m_undoStateId);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
