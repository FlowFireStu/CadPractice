#include "ParameterDialog.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
#include <QVBoxLayout>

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

ParameterDialog::ParameterDialog(const QString& title, QWidget* parent)
	: QDialog(parent)
{
	setWindowTitle(title);

	auto* layout = new QVBoxLayout(this);
	m_form = new QFormLayout();
	layout->addLayout(m_form);

	m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	layout->addWidget(m_buttons);

	connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	RefreshOkState();
}

ParameterDialog::~ParameterDialog() = default;

PointField ParameterDialog::AddPointField(const QString& prefix, const Core::Point3D& initial)
{
	PointField field;

	field.x = AddScalar(tr("%1 X").arg(prefix), initial.x, false);
	field.y = AddScalar(tr("%1 Y").arg(prefix), initial.y, false);
	field.z = AddScalar(tr("%1 Z").arg(prefix), initial.z, false);

	return field;
}

SizeField ParameterDialog::AddSizeField(const Core::Size3D& initial)
{
	SizeField field;

	field.x = AddScalar(tr("尺寸 X"), initial.x, true);
	field.y = AddScalar(tr("尺寸 Y"), initial.y, true);
	field.z = AddScalar(tr("尺寸 Z"), initial.z, true);

	return field;
}

QDoubleSpinBox* ParameterDialog::AddScalar(const QString& label, double initial, bool mustBePositive)
{
	double minimum = mustBePositive ? 0.0 : MinimumCoordinate;

	auto* box = new QDoubleSpinBox(this);
	box->setRange(minimum, MaximumValue);
	box->setDecimals(Decimals);
	box->setSingleStep(StepValue);
	box->setValue(initial);

	connect(box, &QDoubleSpinBox::valueChanged, this, [this] { RefreshOkState(); });

	m_form->addRow(label, box);
	if (mustBePositive)
	{
		m_positiveFields.push_back(box);
		RefreshOkState();
	}

	return box;
}

void ParameterDialog::RefreshOkState()
{
	bool ok = true;

	for (const QDoubleSpinBox* box : m_positiveFields)
	{
		if (box->value() <= 0.0)
		{
			ok = false;
			break;
		}
	}

	m_buttons->button(QDialogButtonBox::Ok)->setEnabled(ok);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
