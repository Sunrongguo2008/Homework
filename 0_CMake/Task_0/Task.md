# Task_0

你将基于一个多模块 C++ 工程（`point_stats`，三维点集统计分析工具），完成从单目标构建到多静态库复用的完整流程。

当前仓库已提供全部 C++ 源码与测试数据，但**刻意留空了构建配置**，需要你自行编写 `CMakeLists.txt`。

## 目录结构

```
point_stats/
├── data/
│   └── points.txt                       # 测试点集数据文件
├── modules/                             # 核心功能模块
│   ├── core/                            # 模块 1：基础点结构与几何计算
│   │   ├── include/
│   │   │   ├── point.hpp
│   │   │   └── vec_math.hpp
│   │   └── src/
│   │       ├── point.cpp
│   │       └── vec_math.cpp
│   ├── stats/                           # 模块 2：统计分析与包围盒计算（依赖 core）
│   │   ├── include/
│   │   │   ├── summary.hpp
│   │   │   └── bounding_box.hpp
│   │   └── src/
│   │       ├── summary.cpp
│   │       └── bounding_box.cpp
│   └── io/                              # 模块 3：文件读取与格式化打印（依赖 core）
│       ├── include/
│       │   ├── loader.hpp
│       │   └── printer.hpp
│       └── src/
│           ├── loader.cpp
│           └── printer.cpp
└── apps/                                # 可执行程序入口
    ├── analyzer/
    │   └── main.cpp                     # 程序 1：完整点集统计分析
    └── validator/
        └── main.cpp                     # 程序 2：数据格式校验与预览（不依赖 stats）
```

## 任务

### 单目标直接构建

1. 在项目根目录新建 `CMakeLists.txt`：
   - 声明最低 CMake 版本为你当前的 CMake 版本；
   - 声明项目名称为 `point_stats`，语言为 `CXX`；
   - 开启编译命令导出：`set(CMAKE_EXPORT_COMPILE_COMMANDS ON)`；
   - 使用 `add_executable` 将 `apps/analyzer/main.cpp` 以及 `modules/` 下的全部 6 个 `.cpp` 文件直接构建为可执行程序 `analyzer`。
2. 使用 CMake 完成配置与编译。
3. 运行 `analyzer`，确认输出正确。
4. 进行一次提交，写清楚这一轮修改你做了什么。

### 附加题：静态库与复用

**什么是库？**

在 C++ 中，**库（Library）**是一组经过编译、用于提供特定功能的代码集合。与可执行程序不同，库**没有 `main()` 入口函数**，无法直接运行，而是作为功能模块供其他可执行程序或其他库调用。使用时通常由两部分配合：

- **头文件（`.hpp`）**：向调用方暴露接口声明（有哪些结构体、函数可以使用）；
- **库文件**：存放这些接口对应的编译后二进制实现。



**为什么不直接把所有 `.cpp` 都写进 `add_executable`？**

在上一阶段中，我们将 `modules/` 下的 6 个 `.cpp` 全部写进了 `analyzer` 的 `add_executable`。但当工程中出现第二个可执行程序 `validator` 时，它同样需要复用 `core` 和 `io` 模块的代码：

- 如果继续直接罗列源文件，同一批 `.cpp` 不得不在多个 `add_executable` 中重复书写并重复编译；
- 如果将公共模块构建为库，每个模块只需**编译一次**，各个可执行程序只需按需**链接**自己依赖的库即可，同时也能明确边界、隔离无关代码（例如 `validator` 完全不依赖 `stats`）。



**什么是静态库（`STATIC`）？**

按链接时机不同，C++ 中的库主要分为**静态库（Static Library）**和**动态库（Shared Library）**，本次练习使用静态库：

- 静态库本质上是多个已编译目标文件的打包归档（常见后缀为 `.a` 或 `.lib`）；
- 在**链接阶段**，链接器会直接将静态库中被用到的代码整合进最终的可执行文件中，生成的可执行文件可以独立运行；
- 相对地，动态库（常见后缀为 `.so` 或 `.dll`）不会被打包进可执行文件，而是在程序运行时才动态加载。



CMake 以 **Target（构建目标）** 为核心管理工程。创建静态库并与其它目标建立依赖关系，主要使用以下两条命令：

**创建静态库：`add_library()`**

```cmake
add_library(<库Target名称> STATIC <源文件1> <源文件2> ...)
```

例如，将两个实现文件构建为名为 `base_lib` 的静态库：

```cmake
add_library(base_lib STATIC src/a.cpp src/b.cpp)
```

- `STATIC` 指定构建静态库；

- 源文件路径相对于当前 `CMakeLists.txt` 所在目录填写，只需列出参与编译的 `.cpp` 文件。



**建立依赖与链接关系：`target_link_libraries()`**

```cmake
target_link_libraries(<使用方Target> PRIVATE <被依赖的库Target1> <被依赖的库Target2> ...)
```

这条命令既可以用于“库依赖另一个库”，也可以用于“可执行程序链接多个库”：

```cmake
# 示例 1：库依赖另一个库
add_library(helper_lib STATIC src/helper.cpp)
target_link_libraries(helper_lib PRIVATE base_lib)

# 示例 2：可执行程序按需链接多个库
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE base_lib helper_lib)
```

- **`PRIVATE` 关键字**：表示这些依赖属于当前 Target 自身构建与链接时的使用需求。如果某个 Target 的源码中直接调用了多个库的函数，需要将这些库都列在它的 `target_link_libraries()` 中；
- **填写 Target 名称**：链接时写的是 `add_library()` 中定义的 Target 名称（如 `base_lib`），而不是编译生成的磁盘文件名（如 `libbase_lib.a` 或 `base_lib.lib`）；
- **声明顺序**：使用 `target_link_libraries()` 时，对应的使用方 Target 需要已经通过 `add_library()` 或 `add_executable()` 创建。



为了提高模块复用性并清晰管理依赖，请将 `modules/` 下的三个模块分别构建为静态库，供不同的可执行程序按需链接。Target 之间的依赖关系如下：

```
                ┌──────────────────────────────┐
                │     core_lib (STATIC)        │
                └──────┬────────────────┬──────┘
                       │                │
         ┌─────────────▼──────┐   ┌─────▼──────────────┐
         │  stats_lib (STATIC)│   │   io_lib (STATIC)  │
         └─────────────┬──────┘   └─────┬──────┬───────┘
                       │                │      │
                ┌──────▼────────────────▼──┐ ┌─▼─────────────────────┐
                │   analyzer (Executable)  │ │  validator (Exec)     │
                └──────────────────────────┘ └───────────────────────┘
```

1. 修改根目录的 `CMakeLists.txt`：
   - 使用 `add_library(... STATIC ...)` 分别创建 `core_lib`、`stats_lib`、`io_lib` 三个静态库 Target；
   - 使用 `target_link_libraries(... PRIVATE ...)` 描述库之间的依赖关系；
   - 将 `analyzer` 修改为仅包含 `apps/analyzer/main.cpp`，并链接其所需的静态库；
   - 新增第二个可执行程序 Target `validator`（源文件为 `apps/validator/main.cpp`），**仅链接它真正需要的库**（不链接 `stats_lib`）。
2. 重新配置并构建工程，分别运行 `analyzer` 与 `validator`，核对输出是否与预期一致。
3. 进行一次提交，写清楚这一轮修改你做了什么。

## 预期运行输出

执行构建，并依次运行 `analyzer` 与 `validator`。

预期输出如下：

```
========== Point Set Analyzer ==========
Loaded points : 4
Centroid      : (1.50, 2.00, 0.50)
Avg norm      : 3.33
Bounding box  : min=(-1.00, 0.00, -1.00), max=(4.00, 4.00, 3.00)
Box diagonal  : 7.55

========== Point Data Validator ==========
Point #1 (p1): (0.00, 0.00, 0.00), norm=0.00
Point #2 (p2): (3.00, 4.00, 0.00), norm=5.00
Point #3 (p3): (-1.00, 2.00, 3.00), norm=3.74
Point #4 (p4): (4.00, 2.00, -1.00), norm=4.58
Validation passed: 4 valid points.
```