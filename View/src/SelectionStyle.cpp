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
	vtkInteractorStyleTrackballCamera::OnLeftButtonUp();
	rotating = false;
}

bool SelectionStyle::IsRotating() const
{
	return rotating;
};

CADPRACTICE_VIEW_NAMESPACE_END
