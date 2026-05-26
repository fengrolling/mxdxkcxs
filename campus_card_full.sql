DROP DATABASE IF EXISTS campus_card;
CREATE DATABASE campus_card;
USE campus_card;

-- 用户表（卡片信息）
CREATE TABLE user (
    card_no VARCHAR(20) PRIMARY KEY,
    name VARCHAR(50) NOT NULL,
    stu_id VARCHAR(20) NOT NULL,
    department VARCHAR(50) NOT NULL,
    phone VARCHAR(20) NOT NULL,
    balance DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    status TINYINT DEFAULT 0 COMMENT '0正常 1挂失 2注销 3异常锁定'
);

-- 操作员表（只保留超级管理员）
CREATE TABLE operator (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    password VARCHAR(50) NOT NULL,
    role ENUM('super') DEFAULT 'super'
);

INSERT INTO operator (username, password) VALUES ('admin', '123456');

-- 交易记录表
CREATE TABLE transaction (
    id INT AUTO_INCREMENT PRIMARY KEY,
    card_no VARCHAR(20) NOT NULL,
    type ENUM('recharge', 'consume') NOT NULL,
    amount DECIMAL(10,2) NOT NULL,
    merchant VARCHAR(50) DEFAULT NULL,
    time DATETIME DEFAULT CURRENT_TIMESTAMP,
    operator_name VARCHAR(50) NOT NULL
);

-- 操作日志表
CREATE TABLE log (
    id INT AUTO_INCREMENT PRIMARY KEY,
    action VARCHAR(255) NOT NULL,
    operator VARCHAR(50) NOT NULL,
    time DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- 卡片事件表（挂失/解挂/补卡）
CREATE TABLE card_event (
    id INT AUTO_INCREMENT PRIMARY KEY,
    card_no VARCHAR(20) NOT NULL,
    event_type ENUM('loss', 'unloss', 'reissue') NOT NULL,
    new_card_no VARCHAR(20) DEFAULT NULL,
    operator VARCHAR(50) NOT NULL,
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- 系统配置表
CREATE TABLE sys_config (
    id INT AUTO_INCREMENT PRIMARY KEY,
    config_key VARCHAR(50) UNIQUE NOT NULL,
    config_value VARCHAR(255) NOT NULL,
    description VARCHAR(255)
);

INSERT INTO sys_config (config_key, config_value, description) VALUES
('default_balance', '0.00', '卡片初始默认余额'),
('daily_recharge_limit', '500.00', '单卡单日最大充值金额'),
('daily_consume_limit', '200.00', '单卡单日累计消费限额'),
('single_consume_limit', '50.00', '单笔消费限额'),
('large_consume_warning', '100.00', '大额消费预警阈值'),
('system_name', '校园一卡通管理系统', '系统名称'),
('server_port', '8080', '服务端口');

-- 商户表
CREATE TABLE merchant (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(50) UNIQUE NOT NULL,
    type ENUM('食堂', '超市', '图书馆', '其他') DEFAULT '其他'
);

INSERT INTO merchant (name, type) VALUES 
('第一食堂', '食堂'), ('第二食堂', '食堂'), ('校园超市', '超市'), ('图书馆', '图书馆');

-- 商品表
CREATE TABLE product (
    id INT AUTO_INCREMENT PRIMARY KEY,
    merchant_id INT NOT NULL,
    name VARCHAR(100) NOT NULL,
    price DECIMAL(10,2) NOT NULL,
    FOREIGN KEY (merchant_id) REFERENCES merchant(id)
);

INSERT INTO product (merchant_id, name, price) VALUES
(1, '包子', 2.50), (1, '豆浆', 1.50), (1, '盖浇饭', 12.00),
(2, '汉堡', 15.00), (2, '可乐', 3.00), (3, '笔记本', 5.00);

-- 初始化示例用户
INSERT INTO user (card_no, name, stu_id, department, phone, balance, status) VALUES
('20240001', '张三', '2024001', '计算机学院', '13800000001', 500.00, 0),
('20240002', '李四', '2024002', '信息学院', '13800000002', 200.00, 0);