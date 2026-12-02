# View

视图层。承载渲染视图控件，把 Qt 窗口与渲染引擎之间的接线收在本模块内。

## 职责边界

**负责**：渲染视图控件、把渲染器接进窗口、把引擎鼠标事件转译成坐标信号、把按键事件流转交给上层。

**不负责**：业务决策、拾取语义判定、几何构造、渲染实现。

**本模块不认识 `Core`。** 它不知道"选中"是什么，不知道点击会带来什么后果。左键只发出一对坐标，按键只提供挂载点——语义全由 `UserInterface` 判定。这条不是自觉，是编译期强制的：`View` 的链接里没有 `Core`。

## 设计要点

### 与 `Core` 平级，不是它的上层

`View` 在依赖图上与 `Core` 同级，二者互不相识：

```
UserInterface
   │      │
   ▼      ▼
 Core    View
   │      │
   └──────┤
          ▼
        Render
```

**若让 `View` 直接调 `Scene::SelectAt`，它就会同时知道渲染与业务**，成为第二个 `UserInterface`。业务判定留在窗口层，`View` 只搬运坐标。

### 左键按下只发坐标，不发"选中"

`leftButtonPressed(displayX, displayY)` 是纯数据信号。谁把它转成选择、转给谁，`View` 一概不管。

坐标契约与 `Scene::SelectAt` 一致：**display 坐标，原点在渲染窗口左下角**。QVTK 递送事件时已把窗口坐标转成这个形式，本模块**不做任何翻转**——重复翻转会让点击位置上下镜像。

### 交互样式：左键让空，右键旋转

默认 trackball 的左键是旋转、右键是缩放，与点选冲突。`SelectionStyle` 把左键留空（只用于点选），右键复用基类的旋转按下/松开。

**右键的 `Up` 必须成对调用基类**，否则旋转状态不会结束。

### 按键不走信号，走事件过滤器挂载点

`InstallKeyEventFilter(filter)` 把上层的过滤器装到内部渲染控件上。这不是把 Esc 的判定搬进 `View`——**`View` 不判定任何按键语义**，它只提供挂载点。

必须这样做，是因为按键事件按下述路径投递：

- 按键只投递给**有焦点**的控件；
- `QVTKOpenGLNativeWidget` 自己 override 了 `event()`，把按键转给引擎交互器并接受掉；
- 因此按键**不会冒泡**到 `QMainWindow`，窗口的 `keyPressEvent` 收不到。

上层拿不到内部控件，所以只能由本模块交出这个挂载点。过滤器只装在一个控件上，因此它收到的按键**必然来自渲染区**，判定方不必再比对事件来源。

### 重绘由上层触发

`Render()` 是普通方法，不是自动的。视图不订阅任何业务信号（它不认识业务层），什么时候重绘由窗口层决定。

**不要给 `RenderView` 加自动重绘机制**：那会让视图开始关心"什么业务变化需要重绘"，把业务知识反向引入本模块。

### 不保存 `Render::Renderer`

构造时取一次引擎渲染器交给渲染窗口，之后**不再引用**传入的渲染器——渲染窗口自己会保持它。

这不只是洁癖：`RenderView` 是 Qt 子控件，销毁时机**晚于**窗口的实现对象。若它保存了 `const Renderer&`，组装根先死、控件后死，就会得到一个静默的悬空引用。

### 控件由控件树管理

内部的 `QVTKOpenGLNativeWidget` 父对象是 `RenderView`，`RenderView` 的父对象由窗口层给定的父控件决定。销毁交给窗口库，本模块不持有任何控件指针的所有权。

### 回调必须经静态入口

`vtkCallbackCommand` 只接受 C 函数指针，成员函数不能直接用作指针，因此 `Impl::OnLeftButtonPressed` 是 `static`。

回调里 `clientData` 是一个 `void*`，而发信号要 `RenderView*`、取交互器要 `QVTKOpenGLNativeWidget*`，所以 `Impl` 同时持有这两个指针。

### observer 必须在 `Impl` 析构时注销

`clientData` 指向 `Impl` 自身。`Impl` 先于控件销毁，因此析构体里必须先 `RemoveObserver`，否则引擎回调会打到已释放的对象上。

## 构建注意

本模块第一次把 Qt 元对象系统带进本项目：`RenderView` 带 `Q_OBJECT` 与自写信号，因此 **`AUTOMOC` 必须开**。`UserInterface` 早有 `AUTOMOC`/`AUTOUIC`，两者互不影响。

需要 VTK 的 `GUISupportQt`（控件）与 `InteractionStyle`（交互样式基类）两个组件。

## 已知边界

| 边界 | 说明 |
|---|---|
| 单视图 | 只承载一个渲染窗口，多视图未做 |
| 只有交互样式替换 | 无正交/透视切换、无视图预设、无网格与坐标轴，这些随本模块后续落地 |
| 拾取粒度只有整体 | `SM_Face` / `SM_Edge` / `SM_Vertex` 未开，见 `docs/dev/规划.md` §2.4 |
| 进不了 `ctest` | 拾取需要视口与相机，没有窗口时调用会直接崩溃，见 `Render/README.md` |
