#include "View/RenderView.h"

#include <QVBoxLayout>

#include <QVTKOpenGLNativeWidget.h>
#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkObject.h>
#include <vtkObjectFactory.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "Render/Renderer.h"
#include "Render/detail/VtkRendererAccess.h"

CADPRACTICE_VIEW_NAMESPACE_BEGIN

namespace
{
	/**
	 * @brief 左键选择、右键旋转的交互样式
	 *
	 * 默认 trackball 的左键是旋转、右键是缩放，与点选冲突。
	 * 这里把左键留空，右键复用基类的旋转按下/松开。
	 * 松开必须成对调用基类 OnLeftButtonUp，否则旋转状态不会结束。
	 */
	class SelectionStyle : public vtkInteractorStyleTrackballCamera
	{
	public:
		vtkTypeMacro(SelectionStyle, vtkInteractorStyleTrackballCamera);
		static SelectionStyle* New();

		void OnLeftButtonDown() override {}
		void OnRightButtonDown() override { vtkInteractorStyleTrackballCamera::OnLeftButtonDown(); }
		void OnRightButtonUp() override { vtkInteractorStyleTrackballCamera::OnLeftButtonUp(); }
	};

	vtkStandardNewMacro(SelectionStyle);
}

class RenderView::Impl
{
public:
	Impl(RenderView* renderView, vtkRenderer* renderer);
	~Impl();

	/** @brief 引擎回调的静态入口：回调只接受 C 函数指针 */
	static void OnLeftButtonPressed(vtkObject* caller, unsigned long event, void* clientData, void* callData);

	RenderView* view = nullptr;
	QVTKOpenGLNativeWidget* vtkWidget = nullptr;

	vtkSmartPointer<vtkCallbackCommand> selectionObserver;
	unsigned long observerTag = 0;
};

RenderView::Impl::Impl(RenderView* renderView, vtkRenderer* renderer)
	: view(renderView)
{
	auto renderWindow = vtkNew<vtkGenericOpenGLRenderWindow>();
	renderWindow->AddRenderer(renderer);

	auto* layout = new QVBoxLayout(view);
	layout->setContentsMargins(0, 0, 0, 0);

	vtkWidget = new QVTKOpenGLNativeWidget(view);
	layout->addWidget(vtkWidget);
	vtkWidget->setRenderWindow(renderWindow);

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
	}
}

RenderView::Impl::~Impl()
{
	// observer 的 clientData 是本对象，必须在本对象销毁前注销
	if (vtkWidget == nullptr)
		return;

	vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();

	if (interactor != nullptr && observerTag != 0)
		interactor->RemoveObserver(observerTag);
}

void RenderView::Impl::OnLeftButtonPressed(vtkObject*, unsigned long, void* clientData, void*)
{
	auto* self = static_cast<Impl*>(clientData);

	if (self == nullptr)
		return;

	vtkRenderWindowInteractor* interactor = self->vtkWidget->renderWindow()->GetInteractor();

	if (interactor == nullptr)
		return;

	const int* position = interactor->GetEventPositions(0);

	self->view->leftButtonPressed(position[0], position[1]);
}

RenderView::RenderView(const Render::Renderer& renderer, QWidget* parent)
	: QWidget(parent)
{
	m_impl = std::make_unique<Impl>(this, Render::RendererAccess::GetVtkRenderer(renderer));
}

RenderView::~RenderView() = default;

void RenderView::Render()
{
	m_impl->vtkWidget->renderWindow()->Render();
}

void RenderView::InstallKeyEventFilter(QObject* filter)
{
	m_impl->vtkWidget->installEventFilter(filter);
}

CADPRACTICE_VIEW_NAMESPACE_END
