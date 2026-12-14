# Task 3 · OpenCV 装甲板识别

我把原来的`main.c`复制了两份文件，然后改成`armor_detector.cpp`调用`armor_detector_impl.cpp`的函数，费了点力气。

编译出动态库，仔细一看，文件名叫 `liblibarmor_detector_impl.so`。原来 CMake 已经帮我加了一个 `lib`，我自己又加了一个🥲

`armor_detector.cpp`调用`armor_detector_impl.cpp`的函数，费了点力气，在 AI 的帮助下，我慢慢理清了声明、定义和链接的关系，也把重复的代码合到了一起。现在调试程序和评测器共用一套计算逻辑，打印和画图都交给调试程序。
