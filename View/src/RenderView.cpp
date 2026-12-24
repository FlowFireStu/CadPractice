#include "View/RenderView.h"

#include <QCursor>
#include <QEvent>
#include <QVBoxLayout>

#include <QVTKOpenGLNativeWidget.h>
#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorObserver.h>
#include <vtkNew.h>
#include <vtkObject.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "Render/Renderer.h"
#include "Render/detail/VtkRendererAccess.h"
#include "SelectionStyle.h"

CADPRACTICE_VIEW_NAMESPACE_BEGIN

namespace
{
	/** @brief 取交互器的事件坐标，取不到时返回 false */
	bool ReadEventPosition(vtkRenderWindowInteractor* interactor, double& displayX, double& displayY)
	{
		if (interactor == nullptr)
			return false;

		const int* position = interactor->GetEventPositions(0);

		if (position == nullptr)
			return false;

		displayX = position[0];
		displayY = position[1];

		return true;
	}

	/** @brief 取交互器上装着的交互样式，类型不符时为空 */
	SelectionStyle* GetSelectionStyle(vtkRenderWindowInteractor* interactor)
	{
		if (interactor == nullptr)
			return nullptr;

		return SelectionStyle::SafeDownCast(interactor->GetInteractorStyle());
	}
}

class RenderView::Impl
{
public:
	Impl(RenderView* renderView, vtkRenderer* renderer);
	~Impl();

	/** @brief 引擎回调的静态入口：回调只接受 C 函数指针 */
	static void OnLeftButtonPressed(vtkObject* caller, unsigned long event, void* clientData, void* callData);
	static void OnMouseMove(vtkObject* caller, unsigned long event, void* clientData, void* callData);
	static void OnLeave(vtkObject* caller, unsigned long event, void* clientData, void* callData);

	RenderView* view = nullptr;
	QVTKOpenGLNativeWidget* vtkWidget = nullptr;

	vtkSmartPointer<vtkCallbackCommand> selectionObserver;
	unsigned long observerTag = 0;

	vtkSmartPointer<vtkCallbackCommand> moveObserver;
	unsigned long moveObserverTag = 0;

	vtkSmartPointer<vtkCallbackCommand> leaveObserver;
	unsigned long leaveObserverTag = 0;
};

RenderView::Impl::Impl(RenderView* renderView, vtkRenderer* renderer)
	: view(renderView)
{
	auto renderWindow = vtkNew<vtkGenericOpenGLRenderWindow>();
	renderWindow->AddRenderer(renderer);

	auto* layout = new QVBoxLayout(view);
	layout->setContentsMargins(0, 0, 0, 0);

	vtkWidget = new QVTKOpenGLNativeWidget(view);
	vtkWidget->setRenderWindow(renderWindow);
	layout->addWidget(vtkWidget);
	vtkWidget->installEventFilter(view);

	if (view->window() != nullptr)
	{
		view->window()->installEventFilter(view);
	}

	vtkRenderWindowInteractor* interactor = renderWindow->GetInteractor();

	if (interactor != nullptr)
	{
		// 必须经 vtkNew 交出：interactor 只额外注册它自己的引用，
		// 裸 New() 返回的那一份没有归属者，会让 style 永不释放
		interactor->SetInteractorStyle(vtkNew<SelectionStyle>());

		selectionObserver = vtkSmartPointer<vtkCallbackCommand>::New();
		selectionObserver->SetCallback(&Impl::OnLeftButtonPressed);
		selectionObserver->SetClientData(this);
		observerTag = interactor->AddObserver(vtkCommand::LeftButtonPressEvent, selectionObserver);

		moveObserver = vtkSmartPointer<vtkCallbackCommand>::New();
		moveObserver->SetCallback(&Impl::OnMouseMove);
		moveObserver->SetClientData(this);
		moveObserverTag = interactor->AddObserver(vtkCommand::MouseMoveEvent, moveObserver);

		leaveObserver = vtkSmartPointer<vtkCallbackCommand>::New();
		leaveObserver->SetCallback(&Impl::OnLeave);
		leaveObserver->SetClientData(this);
		leaveObserverTag = interactor->AddObserver(vtkCommand::LeaveEvent, leaveObserver);
	}
}

RenderView::Impl::~Impl()
{
	// observer 的 clientData 是本对象，必须在本对象销毁前注销
	if (vtkWidget == nullptr)
		return;

	vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();

	if (interactor == nullptr)
		return;

	if (observerTag != 0)
		interactor->RemoveObserver(observerTag);

	if (moveObserverTag != 0)
		interactor->RemoveObserver(moveObserverTag);

	if (leaveObserverTag != 0)
		interactor->RemoveObserver(leaveObserverTag);
}

void RenderView::Impl::OnLeftButtonPressed(vtkObject*, unsigned long, void* clientData, void*)
{
	auto* self = static_cast<Impl*>(clientData);

	if (self == nullptr)
		return;

	double displayX = 0.0;
	double displayY = 0.0;

	vtkRenderWindowInteractor* interactor = self->vtkWidget->renderWindow()->GetInteractor();
	if (!ReadEventPosition(interactor, displayX, displayY))
		return;

	self->view->leftButtonPressed(displayX, displayY);
}

void RenderView::Impl::OnMouseMove(vtkObject*, unsigned long, void* clientData, void*)
{
	auto* self = static_cast<Impl*>(clientData);

	if (self == nullptr)
		return;

	vtkRenderWindowInteractor* interactor = self->vtkWidget->renderWindow()->GetInteractor();

	// 右键拖拽期间鼠标用于旋转视图，此时不报告移动：旋转中高亮会随视角乱跳
	const SelectionStyle* style = GetSelectionStyle(interactor);

	if (style == nullptr || style->IsRotating())
		return;

	double displayX = 0.0;
	double displayY = 0.0;

	if (!ReadEventPosition(interactor, displayX, displayY))
		return;

	self->view->mouseMoved(displayX, displayY);
}

void RenderView::Impl::OnLeave(vtkObject*, unsigned long, void* clientData, void*)
{
	auto* self = static_cast<Impl*>(clientData);

	if (self == nullptr)
		return;

	self->view->mouseLeft();
}

RenderView::RenderView(const Render::Renderer& renderer, QWidget* parent)
	: QWidget(parent)
{
	vtkRenderer* engineRenderer = Render::RendererAccess::GetVtkRenderer(renderer);
	m_impl = std::make_unique<Impl>(this, engineRenderer);
}

RenderView::~RenderView() = default;

void RenderView::Render()
{
	m_impl->vtkWidget->renderWindow()->Render();
}

void RenderView::SetCursorShape(Qt::CursorShape shape)
{
	m_impl->vtkWidget->setCursor(shape);
}

void RenderView::InstallKeyEventFilter(QObject* filter)
{
	m_impl->vtkWidget->installEventFilter(filter);
}

bool RenderView::eventFilter(QObject* watched, QEvent* event)
{
	if (m_impl == nullptr)
		return QWidget::eventFilter(watched, event);

	if (event->type() == QEvent::FocusOut || event->type() == QEvent::WindowDeactivate)
	{
		vtkRenderWindowInteractor* interactor = m_impl->vtkWidget->renderWindow()->GetInteractor();
		SelectionStyle* style = GetSelectionStyle(interactor);

		if (style != nullptr)
		{
			style->ResetRotating();
		}
	}

	return QWidget::eventFilter(watched, event);
}

CADPRACTICE_VIEW_NAMESPACE_END
