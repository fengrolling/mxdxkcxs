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
- （可选）vcpkg 用于管理依赖

### 2. 数据库配置

执行项目根目录下的 `campus_card_full.sql` 初始化数据库。

**方法1（命令行）**：
```bash
mysql -u root -p --default-character-set=utf8mb4 < campus_card_full.sql