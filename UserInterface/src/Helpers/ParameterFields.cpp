#include "Helpers/ParameterFields.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QWidget>

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	/** @brief 坐标与尺寸的输入范围，与引擎容差相比足够宽 */
	constexpr double MinimumCoordinate = -1e6;
	constexpr double MaximumValue = 1e6;
	constexpr double StepValue = 1;
	constexpr int Decimals = 2;
}

Core::Point3D PointField::Value() const
{
	if (x == nullptr || y == nullptr || z == nullptr)
		return Core::Point3D{};

	return Core::Point3D{ x->value(), y->value(), z->value() };
}

Core::Size3D SizeField::Value() const
{
	if (x == nullptr || y == nullptr || z == nullptr)
		return Core::Size3D{};

	return Core::Size3D{ x->value(), y->value(), z->value() };
}

ParameterFields::ParameterFields(QFormLayout* form, QWidget* parent)
	: QObject(parent)
	, m_form(form)
	, m_parent(parent)
{
}

PointField ParameterFields::AddPointField(const QString& prefix, const Core::Point3D& initial)
{
	PointField field;

	field.x = AddScalar(tr("%1 X").arg(prefix), initial.x, false);
	field.y = AddScalar(tr("%1 Y").arg(prefix), initial.y, false);
	field.z = AddScalar(tr("%1 Z").arg(prefix), initial.z, false);

	return field;
}

SizeField ParameterFields::AddSizeField(const Core::Size3D& initial)
{
	SizeField field;

	field.x = AddScalar(tr("尺寸 X"), initial.x, true);
	field.y = AddScalar(tr("尺寸 Y"), initial.y, true);
	field.z = AddScalar(tr("尺寸 Z"), initial.z, true);

	return field;
}

QDoubleSpinBox* ParameterFields::AddScalar(const QString& label, double initial, bool mustBePositive)
{
	const double minimum = mustBePositive ? 0.0 : MinimumCoordinate;

	auto* box = new QDoubleSpinBox(m_parent);
	box->setRange(minimum, MaximumValue);
	box->setDecimals(Decimals);
	box->setSingleStep(StepValue);
	box->setValue(initial);

	m_form->addRow(label, box);
	if (mustBePositive)
	{
		m_positiveFields.push_back(box);
		connect(box, &QDoubleSpinBox::valueChanged, this, [this] { emit validityChanged(); });
		emit validityChanged();
	}

	return box;
}

bool ParameterFields::AllPositive() const
{
	for (const QDoubleSpinBox* box : m_positiveFields)
	{
		if (box->value() <= 0.0)
			return false;
	}

	return true;
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
