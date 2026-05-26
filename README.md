
# 校园一卡通管理系统

基于 **C++ + httplib + MySQL** 的校园一卡通管理 RESTful API 后端，并提供简洁的 Web 前端界面。系统支持管理员登录，实现用户管理、充值消费、挂失解挂补卡、多维度账单查询、操作日志、统计报表、系统配置、数据库备份等功能，并包含消费限额检查、大额消费预警等扩展功能。

> 课程设计作品 | 前后端分离 | Web 界面 | 数据持久化

![GitHub](https://img.shields.io/badge/C++-17-blue?logo=c%2B%2B)
![MySQL](https://img.shields.io/badge/MySQL-8.0-orange)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

---

## ✨ 功能特性

- ✅ **操作员管理**：超级管理员可增删普通操作员、重置密码、查看所有操作日志。
- ✅ **用户管理**：卡号唯一性校验，单个/批量修改用户信息，账户状态（正常/挂失/注销/异常）。
- ✅ **交易管理**：充值、消费（含商户选择），自动生成交易记录，实时更新余额。
- ✅ **信息查询**：卡号精确查询、交易类型+时间区间查询、商户+时间联合查询、异常账户查询。
- ✅ **扩展功能（9项）**：
  - CSV 批量导入/导出
  - 消费统计报告（院系/商户/TOP10用户）
  - 挂失/解挂/补卡（含旧卡注销、余额迁移）
  - 单日/单笔消费限额
  - 大额消费预警
  - 多维度账单查询
  - 日/周/月充值/消费趋势图
  - 系统参数配置（动态修改限额、预警值等）
  - 数据库备份（mysqldump）
- ✅ 全功能 Web 前端界面（HTML/JS + flatpickr）
- ✅ 跨域支持（CORS）
- ✅ 数据持久化（MySQL）

---

## 🗂️ 技术栈

| 层次       | 技术                                                         |
| ---------- | ------------------------------------------------------------ |
| 后端语言   | C++17                                                        |
| Web 框架   | [cpp-httplib](https://github.com/yhirose/cpp-httplib) (header-only) |
| JSON 处理  | [nlohmann/json](https://github.com/nlohmann/json)            |
| 数据库     | MySQL 8.0 (C API)                                            |
| 前端       | HTML5 / CSS3 / JavaScript + [flatpickr](https://flatpickr.js.org/) |
| 构建工具   | Visual Studio 2022/2026                                     |

---

## 🚀 快速开始

### 1. 环境准备

- Windows 10/11（64 位）
- MySQL 8.0 服务已启动
- Visual Studio（含“使用 C++ 的桌面开发”组件）

### 2. 数据库配置

执行项目根目录下的 `campus_card_full.sql` 初始化数据库。

**命令行方式**：
```bash
mysql -u root -p --default-character-set=utf8mb4 < campus_card_full.sql
```

**MySQL 命令行方式**：
```sql
source /path/to/campus_card_full.sql;
```

初始默认管理员账号：`admin` / `123456`

### 3. 后端编译与运行

1. 用 Visual Studio 打开项目，配置属性：
   - 附加包含目录：MySQL `include` 路径；`httplib.h` 和 `json.hpp` 所在目录
   - 附加库目录：MySQL `lib` 路径
   - 附加依赖项：`libmysql.lib`
   - C/C++ → 命令行：添加 `/utf-8`（可选）
2. 编译生成 `校园一卡通管理系统.exe`
3. 运行后端，默认监听 `http://localhost:8080`

### 4. 前端页面

直接用浏览器打开 `index.html` 即可。

---

## 📡 API 接口文档（部分）

| 方法   | 路径                          | 说明             |
|--------|-------------------------------|------------------|
| POST   | `/api/login`                  | 管理员登录       |
| GET    | `/api/users`                  | 获取所有用户     |
| POST   | `/api/users`                  | 新增用户         |
| PUT    | `/api/users/{cardNo}`         | 修改用户         |
| DELETE | `/api/users/{cardNo}`         | 删除用户         |
| POST   | `/api/recharge`               | 充值             |
| POST   | `/api/consume`                | 消费             |
| GET    | `/api/merchants`              | 商户列表         |
| GET    | `/api/products`               | 商品列表         |
| POST   | `/api/loss`                   | 挂失             |
| POST   | `/api/unloss`                 | 解挂             |
| POST   | `/api/reissue`                | 补卡             |
| GET    | `/api/card_events`            | 卡片事件记录     |
| GET    | `/api/logs`                   | 日志查询         |
| GET    | `/api/logs/export`            | 导出日志 CSV     |
| GET    | `/api/bills`                  | 账单查询         |
| GET    | `/api/card_stats`             | 卡片统计         |
| GET    | `/api/trend`                  | 趋势图数据       |
| GET    | `/api/top_merchants`          | 商户排行         |
| GET    | `/api/inactive_cards`         | 空余额/休眠卡片  |
| GET    | `/api/config`                 | 系统配置         |
| POST   | `/api/config`                 | 更新配置         |
| POST   | `/api/backup`                 | 数据库备份       |

> 详细请求/响应格式请参考项目源码或前文完整文档。

---

## 📁 项目结构

```
.
├── main.cpp                # 后端主程序
├── index.html              # 前端界面
├── campus_card_full.sql    # 数据库初始化脚本
├── httplib.h               # HTTP 库
├── json.hpp                # JSON 库
└── README.md               # 项目说明
```

---

## ❓ 常见问题

- **编译找不到 mysql.h**：附加包含目录添加 MySQL `include` 路径。
- **运行缺少 libmysql.dll**：复制到 exe 所在目录。
- **前端跨域**：后端已添加 CORS 头，如仍不行，检查后端是否运行。
- **中文乱码**：所有文件保存为 UTF-8，并设置 `SetConsoleOutputCP(65001)`。

---

## 📄 许可证

[MIT](LICENSE) © 2026 [冯海涛]

---

## 🙏 致谢

- [cpp-httplib](https://github.com/yhirose/cpp-httplib)
- [nlohmann/json](https://github.com/nlohmann/json)
- [flatpickr](https://flatpickr.js.org/)

> 本项目为《面向对象程序课程设计》作品。
```