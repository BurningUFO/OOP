# 物流管理系统设计与实现

本项目是“面向对象程序设计实践（C++）”综合实验交付，题目为“物流管理系统设计与实现”。项目按题目要求提交三个独立程序，功能逐步增强。

## 目录结构

```text
.
├── README.md
├── docs/
│   ├── 00-需求解读.md
│   ├── 01-总体设计.md
│   ├── 02-阶段一质检记录.md
│   ├── 03-阶段二质检记录.md
│   ├── 04-阶段三质检记录.md
│   └── 05-最终验收记录.md
├── report/
│   ├── 实验报告草稿.md
│   └── 实验报告.docx
├── experiment1/
├── experiment2/
└── experiment3/
```

## 三个实验程序

### experiment1

题目一单机版，只实现物流业务管理子系统和用户管理子系统：

- 用户注册、登录、修改密码。
- 用户余额查询、充值。
- 用户发送快递，每件固定扣费 15 元，金额转入管理员账户。
- 快递状态：`PENDING_SIGN`、`SIGNED`。
- 收件用户查看未签收快递并签收。
- 用户查询自己发出和接收的快递。
- 管理员查看所有用户和所有历史快递。

### experiment2

题目二单机增强版，在题目一基础上增加：

- 多身份登录：用户、快递员、管理员。
- 管理员添加、删除快递员。
- 物品继承体系：`Item`、`FragileItem`、`BookItem`、`NormalItem`。
- 计费规则：易碎品 8 元/kg，图书 2 元/本，普通快递 5 元/kg。
- 快递状态：`PENDING_PICKUP`、`PENDING_SIGN`、`SIGNED`。
- 管理员分配快递员。
- 快递员揽收并获得快递费 50% 分成。
- 用户、快递员、管理员多条件查询。

### experiment3

题目三网络版：

- `server.exe` 和 `client.exe` 是不同进程。
- 使用 TCP socket 通信。
- 不使用 RPC 框架。
- 服务端统一管理数据、持久化和业务规则。
- 客户端负责交互、请求构造和响应展示。
- 支持用户登录、改密、余额查询、充值、发送快递，管理员添加/删除/分配快递员，快递员揽收，用户查看未签收快递并签收。
- 支持用户、快递员、管理员通过网络版查询历史数据。

## 编译方式

以下命令在 Windows MinGW g++ 环境验证通过。

### experiment1

```powershell
cd experiment1
g++ -std=c++17 -Wall -Wextra -pedantic src\*.cpp -Iinclude -o experiment1.exe
```

### experiment2

```powershell
cd experiment2
g++ -std=c++17 -Wall -Wextra -pedantic src\*.cpp -Iinclude -o experiment2.exe
```

### experiment3

```powershell
cd experiment3
g++ -std=c++17 -Wall -Wextra -pedantic server\*.cpp common\*.cpp -Icommon -Iserver -lws2_32 -o server.exe
g++ -std=c++17 -Wall -Wextra -pedantic client\*.cpp common\*.cpp -Icommon -Iclient -lws2_32 -o client.exe
```

Linux/macOS 编译 experiment3 时去掉 `-lws2_32`。

## 运行方式

### experiment1

```powershell
cd experiment1
.\experiment1.exe
```

默认管理员：

- 用户名：`admin`
- 密码：`admin123`

### experiment2

```powershell
cd experiment2
.\experiment2.exe
```

默认管理员：

- 用户名：`admin`
- 密码：`admin123`

### experiment3

先启动服务端：

```powershell
cd experiment3
.\server.exe 5050
```

再启动客户端：

```powershell
cd experiment3
.\client.exe 127.0.0.1 5050
```

## 测试建议

### experiment1

```powershell
cd experiment1
g++ -std=c++17 -Wall -Wextra -pedantic tests\basic_flow.cpp src\LogisticsSystem.cpp -Iinclude -o tests\basic_flow.exe
.\tests\basic_flow.exe
```

### experiment2

```powershell
cd experiment2
g++ -std=c++17 -Wall -Wextra -pedantic tests\basic_flow.cpp src\LogisticsSystem.cpp -Iinclude -o tests\basic_flow.exe
.\tests\basic_flow.exe
```

### experiment3

```powershell
cd experiment3
g++ -std=c++17 -Wall -Wextra -pedantic tests\socket_flow.cpp common\*.cpp -Icommon -lws2_32 -o tests\socket_flow.exe
.\server.exe 5051 20 tests\data_basic
.\tests\socket_flow.exe
```

网络测试中服务端会在处理指定数量的连接后退出。测试前可清理 `tests\data_basic` 下的数据文件，避免历史数据影响重复注册用例。

## 已实现功能清单

- 三个独立程序分别对应三个题目。
- 每个程序均可独立编译运行。
- 使用文件持久化用户、管理员、快递员和快递数据。
- 数据文件写入中文说明表头，`#` 开头的说明行会被程序自动跳过，兼容旧版无表头数据。
- 使用类封装数据和行为。
- 题目二、三使用物品继承体系和虚函数 `getPrice() const`。
- 题目三使用真实 TCP socket 进行客户端/服务端通信。
- 题目三协议使用 4 字节网络序长度前缀传输文本负载，避免 TCP 粘包/拆包；登录成功后服务端返回 `sessionId`，后续请求携带会话标识。
- 题目三服务端在常规运行模式下为客户端连接创建处理线程，并用互斥锁保护用户余额、快递状态、快递员分账、会话表和文件写入。
- 快递查询支持大小写不敏感的模糊匹配，可输入部分用户名、部分单号、时间片段或综合关键词。
- 未使用友元函数。
- 除 `main` 和测试 `main` 外，未发现非类成员函数。

## 已知限制

- 密码以明文保存在文本文件中，仅适用于教学实验。
- 文本字段中的 `|` 会被替换为空格，避免破坏持久化格式。
- 文本文件保存失败时没有完整事务回滚机制。
- 网络版客户端每次请求建立一个 TCP 连接，协议简单但结构清晰。
