# 红黑树步骤 JSON 接口

## 编译与运行

需要 Windows PowerShell 和 MinGW `g++`（支持 C++17，且在 `PATH` 中）。在仓库根目录执行：

```powershell
.\internal_interface\build.ps1
.\internal_interface\internal_demo.exe
```

程序读取标准输入中的命令。支持：

```text
insert 3
erase 4
show
quit
```

`exit` 与 `quit` 等效。每条有效命令会重写 `internal_interface/tree.json`，之后逐步写入事件并立即刷新文件；一条 JSON 对象占一行（JSON Lines）。插入和删除事件以 `"type":"step"` 开头，命令结束时追加一条 `"type":"done"`。`show` 只写当前整棵树的 `done` 事件。程序关闭后，最后一条命令对应的 JSON 仍保存在文件中。

终端提示通过 Windows Unicode 控制台接口输出，避免受 PowerShell 当前代码页影响；`tree.json` 始终使用 UTF-8 编码。

示例：

```json
{"type":"step","root":{"key":3,"color":"black","left":null,"right":null},"description":"插入节点 3"}
{"type":"done","root":{"key":3,"color":"black","left":null,"right":null},"description":"插入操作完成：3"}
```

`root` 是树根节点本身；空树时为 `null`。节点结构为 `{key, color, left, right}`，颜色使用 `"red"` 或 `"black"`。

## 文件

- `internal_demo.cpp`：命令行解析、红黑树步骤回调、节点树 JSON 序列化和 `tree.json` 写入。
- `red_black_tree.hpp`：仅供该接口程序使用的红黑树副本，包含每步追踪回调；其依赖的工具头文件通过相对路径复用仓库 `include/` 中内容。
- `build.ps1`：将程序编译为同目录下的 `internal_demo.exe`。
- `tree.json`：程序运行时生成或覆盖的 JSON Lines 输出文件。

公共实现 `include/red_black_tree.hpp` 不会被此程序修改。
