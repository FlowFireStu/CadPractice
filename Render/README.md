# Render

渲染能力层。把本项目的形状转成引擎可渲染的对象，管理渲染器与相机。

## 职责边界

**负责**：形状到渲染对象的转换、渲染器与相机的持有、把渲染器句柄交给窗口层。

**不负责**：几何构造、窗口与控件、业务决策。

本模块是**唯一同时接触两个引擎的地方**——几何引擎和渲染引擎。

## 设计要点

### 公共头里没有引擎类型

渲染器类的头文件中，一个引擎类型都不出现，连前置声明都没有。引擎句柄的声明移到独立的访问头里。

这条比几何模块更严格：几何模块的公共头至少还有引擎类型的前置声明，渲染模块连这个都没有。

### 不可拷贝、不可移动

内部持有引擎的智能指针。拷贝后两个对象会共享同一个底层渲染器，语义不干净。删除拷贝即可，移动也随之被抑制。

### 转换链由引擎库提供

形状到可渲染对象的转换，走引擎自带的两库集成组件，**不需要手写三角化遍历**。

转换过程涉及三类对象：把引擎形状包装成集成对象、以它作为管线源、再挂到渲染对象上。这些细节看源码，不必记。

### 多渲染对象与句柄

渲染器可同时持有多个渲染对象，每个由一个 `RenderHandle` 标识。

**句柄与业务标识是两个概念**，绝不可互相替代：业务标识（`Core::EntityId`）在实体存在期间恒在；句柄只在"当前处于渲染状态"期间有效，`RemoveObject` 之后即刻作废，重新添加会得到另一个句柄。

`RenderHandle` 是 `std::uint64_t` 的类型别名，提供语义命名与可搜索性，不提供类型隔离。

公共类型按语义成组：`RenderHandle` 与 `SubShapeId` 在 `RenderIds.h`，`PickMode` 与 `HighlightLevel` 在 `RenderEnums.h`。

内部用 `std::map<RenderHandle, RenderObject>` 持有，句柄即键，查找与移除都是对数时间。规模上万个对象时应换成 `unordered_map`。

### 基础显示只显式持有 actor

渲染对象表只显式持有基础 `vtkActor`（以及高亮层的 filter / actor），转换链的其余环节**不需要显式持有**，由引用计数保活：

| 环节 | 保活机制 |
|---|---|
| actor 持有 mapper | `vtkActor::SetMapper` 内部 `Register`（`vtkSetGet.h` 的 `vtkSetObjectBodyMacro`） |
| mapper 持有数据源 | 输入连接的执行体持有 producer 的智能指针 |
| 数据源持有引擎形状包装 | `IVtkTools_ShapeDataSource::myOccShape` 成员 |

转换链的其余环节由 VTK/OCCT 的公开契约保活。子形状高亮层额外存一个 `IVtkTools_SubPolyDataFilter` 指针，只为调用 `SetData` 修改筛选集合；它的 mapper 仍由 actor 持有，不必显式保存。

### 引擎访问口是受控泄漏点

与几何模块同构：`include/Render/detail/VtkRendererAccess.h`，交出非拥有的引擎渲染器指针，只允许本模块实现和窗口层实现包含。

返回指针而非引用，是因为引擎的 API 全部接受指针、所有权由智能指针持有、且必然非空。

### 拾取必须有渲染窗口才能用

`Pick` 转给引擎的拾取器，它需要视口与相机才能把屏幕坐标换算到三维。**没有接入渲染窗口时调用会直接访问违例崩溃**——不是返回空，是崩。

因此拾取路径**无法进 `ctest`**：测试里的 `Renderer` 是裸对象，没有窗口，一调就崩。这与 `开发.md` §8.2 把渲染相关验收列为人工项是同一件事。

`Scene::SelectAt` 的两级反查（坐标 → 句柄 → 标识）本身是纯逻辑，但第一级就要碰引擎，所以整条链只能在有窗口的环境里验证。

### 两处映射必须成对维护

拾取器内部另有一份 `actor → 可选对象` 映射，与本模块的 `renderObjects` 表无法物理合并（第三方库内部结构不可见）。actor 与 OCCT 形状的绑定在 `AddShape` 写入（`SetShapeSource`）、在 `RemoveObject` 注销；selectable object 及其 selection 则由每次 `Pick` 前的 `ConfigurePickerMode` 对渲染器里全部可见、可拾取的 actor 统一惰性创建。改动任一侧都要核对另一侧，这是本模块唯一需要人工保证同步的地方。

### 拾取粒度与子形状标识

`Pick(x, y, mode)` 的 `mode` 取 `Shape` / `Solid` / `Face` / `Edge` / `Vertex`，每次调用前把会用到的模式全部关闭再启用对应模式（`SM_Shape` / `SM_Solid` / `SM_Face` / `SM_Edge` / `SM_Vertex`），不在本模块保存当前模式。`Shape` 映射到 `SM_Shape`，把顶层形状当作一个整体拾取，始终返回整个对象（`subShape` 为空）。`Solid` 映射到 `SM_Solid`：只拾取形状里的实体，独立的点/线/面与壳、线框不可拾；命中后同样返回整个对象。`Face` / `Edge` / `Vertex` 返回 `SubShapeId`；但若命中的子形状就是顶层形状本身（独立的点/线/面按自身粒度拾中），同样返回整个对象（`subShape` 为空）。`SubShapeId` 只在所属顶层形状内唯一，必须与 `RenderHandle` 一起才能确定一个子形状。未知粒度在 `ToVtkSelectionMode` 兜底为 `SM_None`，此时只关闭、不启用任何模式（`SM_None` 不交给拾取器）。

`RenderHandle` 在 `AddShape` 里作为 VIS 顶层形状 id 写入；拾取子形状时用被拾中 actor 绑定的形状自己的 `GetId()` 查询，不从 `RenderHandle` 二次转换。`SubShapeId` 与 `IVtk_IdType` 的互转集中在 `Renderer.cpp` 匿名命名空间的命名函数里。拾取器保留上一次 `Pick` 的结果（下一次 `Pick` 开头清空），因此子形状查询须紧接在 `Pick` 之后。

### 高亮只表达视觉强度，不表达业务语义

`SetHighlighted` 接受一张「`RenderTarget` → `HighlightLevel`」的表，未列出的目标恢复默认外观。`RenderTarget` 是句柄 + 可选子形状：子形状为空表示整个对象，有值表示该对象上的子形状。

`HighlightLevel` 只有 `Soft` / `Strong` 两档；同一目标在表里只出现一次，由 `Scene` 决定取哪一档（选中优先于悬停）。本模块不知道"选中"或"悬停"是什么——把业务状态翻译成档位是 `Scene` 的事（`Scene.cpp` 的 `ApplyHighlight`）。

档位对应的具体颜色是本模块的实现细节，定义在 `Renderer.cpp` 的匿名命名空间里，**不是接口契约**。改颜色不该影响任何调用方。

子形状高亮由每个对象按档位各一个 overlay actor 显示（当前为 `Soft` / `Strong` 两档），只显示被 `IVtkTools_SubPolyDataFilter` 筛选出的子形状，不参与拾取；整体高亮仍改基础 actor 颜色。一次调用写完所有目标：先整体恢复默认，再按表施加档位，结构上不可能出现"档位与实际外观不一致"。

三个实现注意点：overlay 与基础层共面，必须启用 `vtkMapper` 的 polygon offset，并为面、线、点分别设置相对偏移，否则原色会盖住高亮；`IVtkTools_SubPolyDataFilter::SetData` / `Clear` 不调用 `Modified()`，每次改变筛选集合后必须手动 `Modified()`，否则 VTK 管线会复用旧输出；overlay actor 常驻可见，不靠 `VisibilityOn/Off` 控制显示——筛选集合为空时过滤器输出空 polydata，actor 画不出任何东西。

## 构建注意

本模块需要两个引擎，且二者有依赖关系：几何引擎的集成模块在其链接接口里引用了渲染引擎的若干 target。因此渲染引擎的查找必须覆盖这些 target 所需的组件。

几何引擎的组件式查找还需要写全依赖闭包，规则见 `docs/dev/设计.md` §6.3。

### freetype 的部署责任在本模块

`TKService.dll` 静态导入 `freetype.dll`，但 OCCT 只提供 DLL、不提供导入库，`$<TARGET_RUNTIME_DLLS>` 收集不到它。

所以本模块的构建脚本从 `OpenCASCADE_INSTALL_PREFIX` 推导路径后显式拷贝，Debug 取 `bind/`、其余配置取 `bin/`。全项目共用同一输出目录，一处拷贝即可覆盖 EXE 与各测试目标。

## 已知边界

| 边界 | 说明 |
|---|---|
| 高亮只改颜色、线宽与点大小 | `SetHighlighted` 不做描边等其他效果 |
| 句柄在移除后作废 | 重新添加会得到新句柄。这是刻意保留的语义：本项目已确认不需要句柄稳定，见 `docs/dev/规划.md` §2.3 |
| 无"清空全部对象"的入口 | 渲染器可被多场景共享，清空会误删别人的渲染对象，因此不提供该操作 |
