# CadPractice 系统架构

## 1 概览

CadPractice 是一个最小可运行的 CAD 显示骨架：由业务层生成一个长方体，经渲染层转为三角网格，最终在 Qt 窗口中显示。

系统由 5 个 CMake 目标组成，其中 4 个 DLL、1 个 EXE：

```
CadPractice.exe     进程入口（QApplication / QSurfaceFormat）
      │
      ▼
UserInterface.dll   Qt 视图层
      │
      ▼
Business.dll        业务编排 / 组装根
      │
      ├──────────────────┐
      ▼                  ▼
Geometry.dll        Render.dll
（几何构造）         （渲染能力）
      │                  │
      ▼                  ▼
  OCCT (TKPrim)   OCCT (TKIVtk) + VTK
```

依赖关系为严格的有向无环图（DAG）：

```
CadPractice → UserInterface → Business → { Geometry, Render }
```

- Render **不**链接 Geometry
- UserInterface **不**链接 Render
- 下层模块在任何情况下都不得反向引用上层

## 2 模块职责

| 模块 | 类型 | 职责 | 第三方依赖 |
|------|------|------|-----------|
| Geometry | DLL | 生产与持有几何形状 | OCCT（TKPrim） |
| Render | DLL | 把 OCCT 形状转换为 VTK 可渲染对象，管理渲染器与相机 | OCCT（TKIVtk）、VTK |
| Business | DLL | 编排：决定生成什么几何、交给谁渲染；持有场景状态 | VTK（仅持有指针） |
| UserInterface | DLL | Qt 窗口与控件，承载渲染视图 | Qt6、VTK（GUISupportQt） |
| CadPractice | EXE | 进程入口：配置 OpenGL 表面格式、创建 QApplication、显示主窗口 | Qt6、VTK（仅表面格式） |

职责的划分依据是「该模块需要理解哪个领域的知识」：

| 模块 | 懂 OCCT | 懂 VTK | 懂 Qt |
|------|:---:|:---:|:---:|
| Geometry | ✅ | ❌ | ❌ |
| Render | ✅（仅为转换） | ✅ | ❌ |
| Business | ❌ | ✅（仅指针） | ❌ |
| UserInterface | ❌ | ✅ | ✅ |
| CadPractice | ❌ | ✅（仅格式） | ✅ |

## 3 设计思想

### 3.1 领域知识不外泄

每个模块只在自己内部了解所属领域的细节，通过公共头文件把第三方类型挡在编译边界之外。

具体做法是**前向声明 + PImpl**：

- `Geometry/Shape.h` 只写 `class TopoDS_Shape;`，完整类型与 `TopoDS_Shape` 成员全部藏在 `Shape.cpp` 的 `Shape::Impl` 里。业务层编译时看不到 OCCT 的任何一个头文件。
- `Render/Renderer.h` 只写 `class vtkRenderer;`，`vtkRenderer`、`vtkActor` 等全部藏在 `Renderer::Impl` 里。
- `Business/Scene.h` 同理，`Render::Renderer` 与 `Geometry::Shape` 均不出现在公共头文件中。

收益有三点：

1. 更换第三方库版本时，冲击面收敛到对应模块的 `.cpp` 内部；
2. 头文件不引入第三方依赖，编译依赖树小，增量编译快；
3. 公共接口不随第三方 ABI 变动而被动改动。

代价是每个模块的 PImpl 成员 `pImpl`（`std::unique_ptr<Impl>`）会触发 MSVC 的 C4251 告警。该告警在 PImpl 场景下是安全的，本项目选择保留而不屏蔽。

### 3.2 契约类型是层间唯一的握手点

跨层传递的类型只有两个，全部以**引用或裸指针**形式出现：

| 契约 | 生产方 | 中转 | 消费方 | 语义 |
|------|--------|------|--------|------|
| `TopoDS_Shape` | Geometry | Business | Render | 几何数据 |
| `vtkRenderer*` | Render | Business | UserInterface | 渲染视图 |

两者的所有权都清晰：

- `TopoDS_Shape` 归 `Geometry::Shape` 所有，生命周期与其所属 `Shape` 一致；
- `vtkRenderer` 归 `Render::Renderer` 所有，`GetVtkRenderer()` 返回非拥有裸指针。

`Business::Scene` 在这两条链上都是**中转站而非加工厂**——它只搬运引用，不拆解、不复制内容。这决定了业务层的代码形态：极薄，只有编排，没有算法。

### 3.3 单一组装根

`Business::Scene` 是全系统唯一的组装根：只有它同时知道「该生成什么几何」和「该交给哪个渲染器」。

这一条是整个分层能够成立的原因：UserInterface 不知道 Geometry 存在，Render 不知道 Geometry 存在，它们都没有机会绕过业务层直连彼此。一旦有人在 UI 里直接调 `Geometry::MakeBox`，`UserInterface → Geometry` 这条本不该存在的边就出现了，分层即刻失效。

### 3.4 PImpl 位于每个 DLL 边界

PImpl 不是风格偏好，而是跨 DLL 边界的工程约束的产物：

- 屏蔽第三方头文件（见 3.1）；
- 隔离编译依赖；
- 保持相对稳定的 ABI。

因此所有对外暴露的类（`Geometry::Shape`、`Render::Renderer`、`Business::Scene`、`UserInterface::MainWindow`）统一采用该模式，并且一律禁用拷贝、保留移动语义。

## 4 模块定义约定

每个模块有一份 `<模块>Module.h`，作为该模块**命名空间与导出宏的唯一定义处**：

| 模块 | 头文件 | 命名空间宏前缀 | 导出宏 | 导出开关 |
|------|--------|---------------|--------|---------|
| Geometry | `Geometry/GeometryModule.h` | `CADPRACTICE_GEOMETRY_NAMESPACE_*` | `CADPRACTICE_GEOMETRY_API` | `CADPRACTICE_GEOMETRY_BUILD` |
| Render | `Render/RenderModule.h` | `CADPRACTICE_RENDER_NAMESPACE_*` | `CADPRACTICE_RENDER_API` | `CADPRACTICE_RENDER_BUILD` |
| Business | `Business/BusinessModule.h` | `CADPRACTICE_BUSINESS_NAMESPACE_*` | `CADPRACTICE_BUSINESS_API` | `CADPRACTICE_BUSINESS_BUILD` |
| UserInterface | `UserInterface/UserInterfaceModule.h` | `CADPRACTICE_USERINTERFACE_NAMESPACE_*` | `CADPRACTICE_USERINTERFACE_API` | `CADPRACTICE_USERINTERFACE_BUILD` |

命名空间宏提供 `_BEGIN` / `_END` / `_USING` 三种形式，把命名空间集中到宏里，便于将来整体调整模块命名空间而不必改动散落各处的声明。

DLL 符号导出采用手写 `__declspec(dllexport/dllimport)`，由 CMake 在编译该模块时私有定义对应的 `_BUILD` 开关。

补充约定：模块命名空间为 `UserInterface`，而 Qt 的 `uic` 生成 `namespace Ui`，因此 `.ui` 文件中的顶层类名为 `MainWindowUi`，与我们的 `UserInterface::MainWindow` 不冲突。

## 5 运行时联动

启动是一条自顶向下的直线调用，没有回调、没有事件、没有从下往上的通知：

```
main()
 ├─ QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat())
 ├─ QApplication
 └─ UserInterface::MainWindow 构造
     ├─ Impl 成员构造 → Business::Scene 构造
     │   ├─ Geometry::MakeBox(100, 100, 100)
     │   │   └─ BRepPrimAPI_MakeBox → Shape(PImpl 持有 TopoDS_Shape)
     │   └─ Render::Renderer::SetShape(box.GetOcctShape())
     │       ├─ IVtkOCC_Shape
     │       ├─ IVtkTools_ShapeDataSource → vtkPolyDataMapper → vtkActor
     │       └─ renderer->AddActor(); renderer->ResetCamera()
     ├─ setupUi(this)
     ├─ new QVTKOpenGLNativeWidget(占位 widget) → 加入布局
     ├─ setRenderWindow(vtkGenericOpenGLRenderWindow)
     ├─ AddRenderer(scene.GetRenderer())
     └─ renderWindow()->Render()
 └─ show() / exec()
```

数据向上流（`TopoDS_Shape` → `vtkRenderer` → 窗口），控制向下走（构造与调用），一次成型。

几何到 VTK 的转换使用 OCCT 自带的 VTK 集成组件（VIS）：`IVtkOCC_Shape` 包装 `TopoDS_Shape`，`IVtkTools_ShapeDataSource` 作为 VTK 管线源输出 `vtkPolyData`，不需要手写三角化遍历。

## 6 构建产物与依赖传递

根 `CMakeLists.txt` 只负责项目级设置、`find_package` 与 `add_subdirectory`；每个模块一份 `CMakeLists.txt`，全部采用 target-based 写法。

| 目标 | 输出 | 链接 |
|------|------|------|
| Geometry | `Geometry.dll` | `TKPrim` |
| Render | `Render.dll` | `VTK::RenderingCore`、`VTK::RenderingOpenGL2`、`VTK::InteractionStyle`、`TKIVtk` |
| Business | `Business.dll` | `Geometry`、`Render`、`VTK::RenderingCore` |
| UserInterface | `UserInterface.dll` | `Business`、`Qt6::Widgets`、`VTK::GUISupportQt` |
| CadPractice | `CadPractice.exe` | `UserInterface`、`Qt6::Widgets`、`VTK::GUISupportQt` |

统一输出到 `build/bin/<CONFIG>/`，避免不同配置的同名 DLL（尤其是 Qt 的 debug 版）互相覆盖。

运行时依赖通过 POST_BUILD 处理：

- `$<TARGET_RUNTIME_DLLS:CadPractice>` 自动收集并拷贝 OCCT / VTK 的 DLL；
- `windeployqt` 布置 Qt 运行库与插件；
- `freetype.dll` 单独拷贝——OCCT 的 `TKService` 依赖它，但它不是链接期可见的依赖，`TARGET_RUNTIME_DLLS` 取不到。路径由 `CMakeUserPresets.json` 中的 `FREETYPE_DIR` 提供。

依赖根目录同样集中在 `CMakeUserPresets.json`：`Qt6_ROOT`、`VTK_ROOT`、`OpenCASCADE_ROOT`、`FREETYPE_DIR`。

## 7 约束

以下约束是这套分层能够长期维持的前提：

1. **`#include` 只能朝下层。** `Render/` 中不出现 `Geometry/`，`Geometry/` 中不出现 `Business/`。检查手段只需观察各模块源码内 `#include "模块名/..."` 的分布。
2. **新增公共头文件类型前，先判断它是否会让上层被迫了解某个第三方库。** 会，则使用前置声明或 PImpl。
3. **命名空间与导出宏只写在 `<模块>Module.h`。**
4. **只有 `Business` 可以同时引用 `Geometry` 与 `Render`。** 其他模块绕过业务层直连，即为分层破坏。
5. **CMake 的 `target_link_libraries` 即架构的依赖图本身**，`PUBLIC` / `PRIVATE` 的选择具有架构含义，不只是构建配置。
