# 多用户聊天室（Qt 5.12.11 · 多线程）

东莞理工学院《Qt 应用程序开发》实验四：基于多线程技术的多用户聊天室。

## 一、功能

- 客户机 / 服务器模型，服务器端使用 `QTcpServer` + `QThreadPool`，每条连接占用一个工作线程；
- 客户端登录（昵称唯一校验）、在线用户列表实时同步；
- 群发消息广播到所有在线用户，含发送者本人回显，保证顺序一致、不重不漏；
- 私聊消息由服务器中转，只有目标用户与发送者可见；
- 服务器启动 / 停止状态明确，界面显示监听地址、连接数、峰值、线程池上限；
- 客户端连接失败、服务器关闭、对端异常掉线时都有明确提示，并支持重新连接；
- 服务器端所有收发与业务日志写入 `bin/logs/server-*.log`，日志中带工作线程编号，便于观察线程分配。

## 二、目录结构

```
ChatRoom/
├─ ChatRoom.pro          # subdirs 顶层工程
├─ common/               # 协议编解码静态库（服务器与客户端共用）
│   ├─ protocol.h/.cpp
├─ server/               # 服务器
│   ├─ chatserver.h/.cpp     # 监听、会话管理、广播、私聊中转（主线程）
│   ├─ chatsession.h/.cpp    # 单条连接（socket 在工作线程中创建与读写）
│   ├─ serverwindow.h/.cpp   # 服务器界面
│   └─ main.cpp
├─ client/               # 客户端
│   ├─ chatclient.h/.cpp     # 异步 socket 网络层
│   ├─ clientwindow.h/.cpp   # 客户端界面
│   └─ main.cpp
├─ tools/shots.cpp       # 演示脚本：真实回环连接，按剧本跑一遍并抓图
├─ test/chat_test.py     # 并发与异常测试脚本（原始 socket，独立于 Qt）
├─ screenshots/          # 由 shots 脚本生成的真实运行截图
└─ bin/                  # 编译产物（含 Qt 运行库）
```

## 三、编译与运行

1. 用 Qt Creator 打开 `ChatRoom.pro`，选择 Qt 5.12.11 MinGW 64-bit 套件，直接构建；
2. 命令行方式（MinGW）：

```
qmake ChatRoom.pro -spec win32-g++
mingw32-make -j8
```

3. 运行顺序：先启动 `bin/ChatServer.exe`（端口默认 8888，也可 `--listen 8901` 指定），
   再启动多个 `bin/ChatClient.exe --nick Alice`（`--nick` 可省略，界面里填昵称）。

## 四、线程模型

- 服务器主线程：`ChatServer` 持有用户表 `QHash<QString, ChatSession*>`，只在主线程读写，
  因此不需要加锁；
- 工作线程：`ChatSession::runSocket()` 由线程池执行，`QTcpSocket` 在该线程内创建并驱动，
  读数据、解析、写数据都发生在同一线程；
- 跨线程通信：主线程 `emit outbound(line)`，工作线程以 `QueuedConnection` 接收后写 socket；
  工作线程 `emit packetReceived(session, packet)`，主线程以 `QueuedConnection` 接收后处理业务。
  用户表的增删只可能发生在主线程，避免了“一个线程改表、另一个线程遍历”的竞态；
- 客户端只有一条连接，直接用 `QTcpSocket` 的异步信号（`readyRead` / `disconnected`），
  不额外开线程，界面不会卡死。

## 五、测试

```
python test/chat_test.py 8901
```

覆盖 8 个场景：三个客户端在线且列表一致、广播不重不漏、私聊仅目标可见、连发 50 条不丢不乱序、
正常退出后列表同步、异常断开（RST）后服务器不崩、重复昵称被拒、5 个客户端快速异常进出后列表收敛。