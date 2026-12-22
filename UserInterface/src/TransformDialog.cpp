#include "TransformDialog.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

TranslateDialog::TranslateDialog(QWidget* parent)
	: ParameterDialog(tr("平移选中的几何体"), parent)
{
	m_delta = AddPointField(tr("位移"), Core::Point3D{});
}

Core::Vector3D TranslateDialog::Delta() const
{
	const Core::Point3D value = m_delta.Value();
	return Core::Vector3D{ value.x, value.y, value.z };
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
