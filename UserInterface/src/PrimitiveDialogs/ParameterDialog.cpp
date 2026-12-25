#include "PrimitiveDialogs/ParameterDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QPushButton>
#include <QVBoxLayout>

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

ParameterDialog::ParameterDialog(const QString& title, QWidget* parent)
	: QDialog(parent)
	, m_form(new QFormLayout())
	, m_fields(m_form, this)
{
	setWindowTitle(title);

	auto* layout = new QVBoxLayout(this);
	layout->addLayout(m_form);

	m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	layout->addWidget(m_buttons);

	connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(&m_fields, &ParameterFields::validityChanged, this, [this] { RefreshOkState(); });

	RefreshOkState();
}

ParameterDialog::~ParameterDialog() = default;

PointField ParameterDialog::AddPointField(const QString& prefix, const Core::Point3D& initial)
{
	return m_fields.AddPointField(prefix, initial);
}

SizeField ParameterDialog::AddSizeField(const Core::Size3D& initial)
{
	return m_fields.AddSizeField(initial);
}

QDoubleSpinBox* ParameterDialog::AddScalar(const QString& label, double initial, bool mustBePositive)
{
	return m_fields.AddScalar(label, initial, mustBePositive);
}

void ParameterDialog::RefreshOkState()
{
	m_buttons->button(QDialogButtonBox::Ok)->setEnabled(m_fields.AllPositive());
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
