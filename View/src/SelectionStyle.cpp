#include "SelectionStyle.h"

#include <vtkObjectFactory.h>

CADPRACTICE_VIEW_NAMESPACE_BEGIN

vtkStandardNewMacro(SelectionStyle)

void SelectionStyle::OnLeftButtonDown()
{
}

void SelectionStyle::OnRightButtonDown()
{
	rotating = true;
	vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
}

void SelectionStyle::OnRightButtonUp()
{
	ResetRotating();
}

bool SelectionStyle::IsRotating() const
{
	return rotating;
};

void SelectionStyle::ResetRotating()
{
	if (!rotating)
		return;

	rotating = false;
	vtkInteractorStyleTrackballCamera::OnLeftButtonUp();
}

CADPRACTICE_VIEW_NAMESPACE_END
