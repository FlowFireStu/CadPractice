# UserInterface

窗口与控件层。承载渲染视图，把用户操作转成对业务层的调用。

## 职责边界

**负责**：窗口与控件、把渲染视图装进界面、把用户操作与输入转成业务调用、把业务信号转成界面状态。

**不负责**：几何构造、渲染实现、引擎接线、业务决策（包括业务参数）。

它**不包含几何模块的头文件，也不出现任何几何类型**，**也不包含任何引擎头文件**。业务参数由 `Core` 决定，窗口层只表达"用户要一个长方体"；引擎接线全在 `View`。

## 设计要点

### 界面状态一律由信号驱动

窗口层不在操作方法里手动刷新任何控件。业务层信号经 `SignalBridge` 转成 Qt 信号后，窗口只 `connect` 这些信号：

| 信号 | 界面反应 |
|---|---|
| `selectionChanged` | 状态栏文案、删除选中菜单置灰、变换窗口已选数量刷新、重绘 |
| `entitiesChanged` | 清空菜单置灰、重绘 |
| `undoStateChanged` | 撤销与重做菜单置灰（不重绘） |

新增操作时不必记得刷新界面——这是手动刷新必然遗漏的地方。`SignalBridge` 是唯一接触 `Core::Signal` 的地方。

### 左键点选：坐标由视图来，语义由业务层定

`View::RenderView` 只发出 `leftButtonPressed(displayX, displayY)`，本层接过来调 `SceneEditor::SelectAt`。

**"这个坐标意味着什么"是业务层的判断**，视图不参与。这也是 `View` 不认识 `Core` 的原因：一旦它认识，就会开始自己判定选中。

### Esc 走事件过滤器，不绑菜单快捷键

Esc 的语义是"取消当前操作"，由窗口层两级分派（`MainWindow::Impl::CancelCurrent`）：处于选择模式时先退出模式（保留选中、清悬停），否则清空选中。把它写成「取消选中」菜单项的快捷键，将来取消草图拖拽就得改那个菜单项。

因此菜单项 `取消选中` 不带快捷键，Esc 经事件过滤器转给 `CancelCurrent()`。这里有个必须知道的前提：

- 过滤器**必须装在渲染控件上**，因为按键只投递给有焦点的控件，而渲染控件自行处理 `event()`、不会冒泡到窗口；
- 渲染控件在 `View` 内部，本层拿不到，因此用 `RenderView::InstallKeyEventFilter(this)` 把过滤器装进去；
- 过滤器只装在一个控件上，**来源唯一**，`eventFilter` 里不必再比对 `watched`。

### 只做接线与转发

本模块承担：建控件、装视图、把鼠标与按键转成对业务层的调用、把菜单动作转成命令、订阅业务信号刷新界面。它不做业务决策。

用户点"添加圆柱"时，先弹对话框收集底面圆心、半径与高度，再调用 `SceneEditor::AddCylinder(anchor, radius, height)`。**本层只收集数值，不构造任何几何类型**：坐标与尺寸用 `Core/GeometryData.h` 里的 `Point3D` / `Size3D`，它们在 `Core::` 命名空间下，与几何模块无关。用户取消对话框时不调用业务层。

### 目录组织

内部源码按职责分目录，公共头仍只在 `include/UserInterface/` 下：

| 目录 | 内容 |
|---|---|
| `src/MainWindow/` | `MainWindow.cpp` / `.ui` |
| `src/PrimitiveDialogs/` | 仍保留的模态参数对话框：`ParameterDialog` 基类与 `BoxDialog` 等五个图元创建对话框 |
| `src/Helpers/` | 可复用辅助：参数输入字段搭建 `ParameterFields`（含 `PointField` / `SizeField`），以及把业务信号转成 Qt 信号的 `SignalBridge` |
| `src/ToolWindows/` | 通用浮动窗口容器 `ToolWindow` 与工具内容基类 `ToolPanel` |
| `src/ToolWindows/Transform/` | 变换窗口内容：`TransformPanel` 与各自独立的 `TranslatePanel` / `RotatePanel` / `MirrorPanel` 派生类文件 |
| `src/ToolWindows/Boolean/` | 布尔窗口内容：`BooleanPanel` 基类与 `UnionPanel` / `CutPanel` / `CommonPanel` |

### 参数对话框

**对交出 DTO，不交出下标**：`BoxDialog::Anchor()` 返回 `Core::Point3D`，`Size()` 返回 `Core::Size3D`。调用点因此不出现 `values[3]` 这类写法——把 x/y/z 顺序写错在类型上就不可能。

尺寸字段为 0 或负数时确定按钮置灰，与几何层的退化判定一致，避免用户填完才被拒绝。这是界面提示，不是第二套校验：真正的判定仍只有几何层一处。

**业务操作一律经 `SceneEditor`**，包括撤销与重做。本层不接触命令，也不持有命令栈：业务层已经保证每次操作都进入历史。

**本层只认识 `SceneEditor`**，不认识 `Scene`。`AppController` 只交出编辑器，因此本层在结构上无法绕过业务层直接改场景。

### 删除走选中集合，不按序号

删除入口是「删除选中的几何体」菜单（快捷键 Del）：先在视图里左键点选，再点菜单或按 Del；未选中时菜单置灰。

删除走 `RemoveEntitiesCommand`——一条命令删一批、一步撤销，信号也只发一次。这也是多选删除只产生一步撤销的原因。

只删以整个实体为目标选中的项：仅选中了某个面/边/点的实体跳过，不产生撤销步；独立线段/矩形被选中时目标就是它自身，照常删除。

界面上没有"输入序号删除"这类入口，`Scene` 与 `UserInterface` 都不需要把标识暴露给用户。

### 通用工具窗口与选中集合

`ToolWindow` 是非模态 `QDialog` 外壳，只负责标题、内容区和 `WA_DeleteOnClose`，不认识 `Core`。工具内容是一个独立 `QWidget`，通过 `SetContent` 嵌入。`MainWindow::Impl` 用 `QPointer<ToolWindow>` 跟踪唯一的工具窗口：打开新的之前先关闭旧的，关闭即销毁。

`ToolPanel` 是所有工具内容的公共基类，只提供 `applied()` 信号；`TransformPanel` 与 `BooleanPanel` 都直接继承 `ToolPanel`，各自维护自己的选中集合。`MainWindow::Impl::OpenToolWindow` 统一管理工具窗口：打开前与窗口 `finished` 时都把选择模式设为 `None`，选中项保留。

两个面板共用的收集规则（各自实现）：

- 打开时把当前整实体选中项放入目标集合，仅子形状选中的实体不计入。
- 布尔窗口的目标/工具按钮放入 `QButtonGroup`（非独占），`SelectionMode` 通过按钮属性绑定，由统一槽处理互斥与取消；勾选时进入对应模式，再次点击取消，外部退出模式时取消按钮勾选，切换目标/工具时不会把已收集的集合挪走。
- 每次 `selectionChanged` 比较当前与上次整实体选中集合：消失的 id 从目标/工具集合移除；新增的 id 仅在对应按钮勾选时加入该集合，两个都未勾选则忽略。
- 已归入目标的实体不能直接改成工具，需先取消选中再重选；删除、撤销、清空选择都通过差量同步。
- 数量标签与应用按钮由各自面板刷新。

`TransformPanel` 的公共外壳由 `TransformPanel.ui` 描述（目标选择按钮、已选数量、应用按钮）；`TranslatePanel` / `RotatePanel` / `MirrorPanel` 只持有自己的参数字段并实现 `ApplyTransform`。变换窗口使用自己收集的目标集合：打开时当前选中项进入目标，按钮激活期间新选中的整实体才追加，数量显示与应用都以该集合为准。平移、旋转、镜像仍从界面输入数值参数；旋转角度在界面内换算成弧度后交给 Core，**度只存在于界面输入**。应用后窗口关闭并退出选择模式；替换按既有语义清空选中，不支持在窗口内连续应用。

### 布尔窗口

菜单为「编辑 → 布尔 → 并 / 差 / 交」，三个操作各打开一个独立的非模态窗口：

| 面板 | 目标行 | 工具行 | 保留选项 | 应用条件 |
|---|---|---|---|---|
| `UnionPanel` | 选择目标 + 数量 | 无 | 无 | 目标 ≥2 |
| `CutPanel` | 选择目标 + 数量 | 选择工具 + 数量 | 工具行「保留工具」 | 两组各 ≥1 |
| `CommonPanel` | 选择目标 + 数量 | 选择工具 + 数量 | 目标行「保留目标」、工具行「保留工具」 | 两组各 ≥1 |

保留复选框默认不勾选。`BooleanPanel` 的公共布局由 `BooleanPanel.ui` 描述（目标行、工具行、保留复选框、应用按钮）；三个派生面板只配置显示哪些行与保留选项，并实现应用条件与运算调用。应用成功后窗口关闭并退出选择模式，结果未产生或输入非法时弹窗提示并保持窗口打开。并操作没有保留选项，输入目标总被结果替换。

### 传递渲染器的原因

窗口层**不链接 `Render`**，但构造 `RenderView` 时需要传一个 `Render::Renderer`：

```cpp
view = new View::RenderView(controller->GetRenderer(), ui->centralWidget);
```

`Render::Renderer` 在 `RenderView.h` 里只是前置声明、按 const 引用传递，因此本模块编译期不需要 `Render` 的头路径。本层**从不对渲染器调用任何方法**，只是把它从前置声明的位置搬到 `View` 的构造参数上。

不要把 `Render` 加回链接列表：那意味着本层可以随手 `#include "Render/Renderer.h"` 并调用渲染方法，绕开 `Scene`。

### 双构造函数

- 默认构造：窗口自建组装根，控制器生命周期与窗口绑定；
- 注入构造：接收外部共享的组装根，适用于需要与调用方共享控制器的场景。

注入版本对空指针做兜底，同样自建一个。注意判空要检查**移动后的成员**而不是参数——参数已被转移，检查它恒为空。

### 界面对象在实现对象内部

窗口类不留任何控件成员，`Ui::MainWindowUi` 的独占指针放在 `Impl` 里，控件一律经 `ui->xxx` 取用。这样公共头不需要 `Ui` 的前置声明，也不必为几个动作、状态栏各存一份指针——那些引用本来就是 `ui` 里字段的副本。

`Impl` 构造函数一次做完建界面、装视图、接动作与信号，不设单独的 `Initialize()`。窗口本身只保留 `m_impl` 与 `eventFilter`：`eventFilter` 必须是窗口的虚函数重写，`connect` 的上下文也必须是窗口，`Impl` 不是 `QObject`，这两处搬不走。

### 视图由控件树管理

`View::RenderView` 直接用 `new` 创建并挂到 `centralWidget` 上，`Impl` 只存裸指针。

**不要给它套 `unique_ptr`**：它的所有权属于控件树，包裹一层会让"由谁销毁"出现两个答案。

由此产生一条硬约束：**视图销毁晚于 `Impl`**（`Impl` 是窗口成员，销毁在 `QMainWindow` 基类析构之前，而子控件在那之后才销毁）。因此 `Impl::~Impl` 是默认实现，**不得访问视图**。这一点能成立的前提是 `RenderView` 不保存 `const Renderer&`，详见 `View/README.md`。

### 界面对象与视图的父子关系

两者都挂到 `centralWidget` 下，但由不同机制管理：`ui` 由 `Impl` 独占，视图由控件树接管。这是有意的分野——`ui` 是生成代码的容器、跟着 `Impl` 走；视图是公开类、可以独立构造与测试。

### 控件生命周期归窗口库管

少数直接用 `new` 创建的控件是例外：它们的父对象是窗口控件树，由窗口库负责销毁。

### 命名冲突

窗口库的界面编译器会生成一个 `Ui` 命名空间。若 `.ui` 文件里的顶层类名与本模块的窗口类同名，会在 `Ui` 命名空间里混淆。两者必须不同名——这是本模块特有的约束，因为只有本模块用了界面描述文件。

### 布局预留

渲染控件被放进一个嵌套的布局容器，为将来在渲染区上方加工具栏留出位置。

### 界面文本一律可翻译

本模块所有面向用户的文本都走 `tr()`，为将来翻译留接口。当前没有翻译文件，运行时行为与直接写字面量相同。

| 来源 | 写法 | 上下文 |
|---|---|---|
| `.ui` 文件 | 界面编译器自动包 `translate`，**不必手改** | `MainWindowUi` |
| `.cpp` 的界面文本 | `MainWindow::tr("...")` | `MainWindow` |

**为什么不用 `QObject::tr()`**：`tr()` 由 `Q_OBJECT` 宏展开，绑定各自类的 `staticMetaObject`。`QObject` 本身没有可直接调用的 `tr()`，即便能调，上下文也会退化成 `QObject`，失去区分度。

**为什么必须写 `MainWindow::` 前缀**：`Impl` 是嵌套类，裸写 `tr("...")` 也能编译——C++ 作用域查找会向外层延伸，解析到 `MainWindow::tr`。但 `lupdate` 是静态解析，看到裸 `tr(` 就归入当前所在的类，即 `MainWindow::Impl`。于是**提取上下文与运行时上下文分裂**：条目被记在 `MainWindow::Impl` 下，运行时却查 `MainWindow`，译文静默不生效。

`Impl` 没有 `Q_OBJECT`，moc 不处理它，所以它没有自己的 `staticMetaObject`，`tr` 必然绑定外层。写全前缀让两者一致。

**为什么 `Impl` 里也能调**：`tr()` 是 public 静态函数，`MainWindow::tr(...)` 在任何位置都可用，不需要 `Impl` 是 `QObject`。

**已知限制**：`lupdate` 静态解析看不到命名空间宏的展开，会对 `MainWindow::tr` 报 `Qualifying with unknown namespace/class`。条目仍被正确提取并归入 `<name>MainWindow</name>`，警告可忽略——不要为了消除它改动命名空间宏。

## 改动注意

改了 `.ui` 文件只需重新编译，界面代码会自动重新生成，不需要手动跑代码生成工具。

**不要在窗口层直接调几何模块。** 即使编译器当前允许，那也是分层破坏；业务决策走 `Core`。

**不要在窗口层直接调渲染接口复位相机。** 用 `SceneEditor::FitView()`。`GetRenderer()` 返回 const 引用，本来就调不了非 const 的渲染方法，这个限制是有意的。

**不要试图绕过业务层改场景状态。** `AppController` 不交出 `Scene`，因此这在结构上做不到；那样改的操作也不会进历史。

**不要在操作方法里手动刷新界面。** 界面刷新由信号驱动，手动刷新会在新增操作时遗漏。

**不要在窗口层包含引擎头文件或在 Qt 控件上直接接引擎回调。** 那是 `View` 的职责，并且会立刻让 `UserInterface.dll` 带上引擎运行时依赖，`tools/check-architecture.ps1` 会判定失败。
