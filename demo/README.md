# 红黑树可视化演示

## 功能

这是一个本地运行的红黑树交互演示。网页接收整数，并将查找路径、插入或删除、重新着色、旋转以及节点替换等步骤逐帧绘制出来。步骤间隔可在 0.3 至 1.5 秒之间调整，默认值为 0.8 秒。

演示服务只监听本机地址 `127.0.0.1:8765`。树数据保存在服务进程内存中，停止并重启服务后会重新从空树开始。

## 启动与停止

运行环境：Windows PowerShell、C++17 编译器 MinGW `g++`（需在 `PATH` 中）。

在仓库根目录执行：

```powershell
.\demo\run.ps1
```

然后用浏览器打开 <http://127.0.0.1:8765>。启动脚本会先编译服务，再以前台方式运行 HTTP 服务器；服务器需要持续运行才能提供网页，因此命令不会自动结束。演示完成后按 `Ctrl+C` 停止，脚本会清理临时目录中的服务可执行文件。

## 页面操作

- 在整数框中输入 32 位整数，点击“插入”“删除”或“查找”；按 Enter 等同于插入。
- 点击“清空”移除所有节点。
- 每次操作会播放服务返回的步骤快照；操作按钮在播放期间暂时禁用。
- 用“步骤间隔”滑块调整相邻帧之间的等待时间。
- 红色和黑色圆点分别表示红节点和黑节点；查找或调整过程中，当前关注节点会以描边突出显示。

## HTTP 接口

前端和服务使用同源请求，无需单独启动网页开发服务器或配置 CORS。

| 方法 | 路径 | 用途 |
| --- | --- | --- |
| `GET` | `/api/state` | 获取当前树的快照 |
| `POST` | `/api/operation?op=insert&value=<整数>` | 插入整数 |
| `POST` | `/api/operation?op=erase&value=<整数>` | 删除整数 |
| `POST` | `/api/operation?op=find&value=<整数>` | 查找整数 |
| `POST` | `/api/operation?op=clear` | 清空树 |

操作响应包含 `snapshot`（最终树）、`focus`（最终关注值）和 `result`。`result.trace` 是按顺序排列的步骤数组，每一步包含动作类型、关注值以及该时刻的完整树快照。快照节点形状为 `{key, color, left, right}`，空子树为 `null`。

## 文件说明

| 文件 | 用途 |
| --- | --- |
| `demo/README.md` | 本演示的启动、操作、接口和文件说明。 |
| `demo/run.ps1` | 使用 MinGW 编译 `server.cpp`，启动本地服务，并在退出时清理临时可执行文件。 |
| `demo/server.cpp` | 提供网页静态资源和 HTTP API；持有演示用红黑树、收集步骤事件，并用互斥锁保护并发请求。 |
| `demo/tree_snapshot.hpp` | 将演示树递归序列化为 JSON 快照，供最终状态和每个动画步骤使用。 |
| `demo/web/index.html` | 页面结构、整数输入、操作按钮、播放间隔滑块和树图容器。 |
| `demo/web/app.js` | 校验输入、调用 API、按步骤间隔播放快照，并用 SVG 绘制节点和连线。 |
| `demo/web/style.css` | 页面布局、颜色、节点高亮和窄屏样式。 |
| `demo/web/red_black_tree.hpp` | 为演示单独保留的红黑树副本；在此加入步骤回调，不改动公共实现。它通过相对路径复用 `include/` 中的辅助头文件。 |
| `third_party/cpp-httplib/httplib.h` | 本地 HTTP 服务使用的 header-only `cpp-httplib` 0.18.6。 |
| `third_party/cpp-httplib/LICENSE` | `cpp-httplib` 随附的 MIT 许可证文本。 |

公共容器实现仍位于 `include/red_black_tree.hpp`；演示副本与公共实现分开，避免可视化逻辑影响其他容器或测试。
