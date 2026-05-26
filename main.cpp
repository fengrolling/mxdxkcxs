#define _CRT_SECURE_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <memory>
#include <cstring>
#include <cmath>

#include <mysql.h>
#include <nlohmann/json.hpp>
#include "httplib.h"

using json = nlohmann::json;
using namespace std;

MYSQL* g_conn = nullptr;

string getCurrentTime() {
    time_t now = time(nullptr);
    tm tm_now;
    localtime_s(&tm_now, &now);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_now);
    return string(buf);
}

void addLog(const string& action, const string& operatorName) {
    char sql[512];
    snprintf(sql, sizeof(sql), "INSERT INTO log (action, operator, time) VALUES ('%s', '%s', '%s')",
        action.c_str(), operatorName.c_str(), getCurrentTime().c_str());
    mysql_query(g_conn, sql);
}

httplib::Response json_response(const json& j, int status = 200) {
    httplib::Response res;
    res.status = status;
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    res.body = j.dump();
    return res;
}

httplib::Response options_response() {
    httplib::Response res;
    res.status = 204;
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    return res;
}

double getConfigDouble(const string& key) {
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT config_value FROM sys_config WHERE config_key='%s'", key.c_str());
    if (mysql_query(g_conn, sql)) return 0;
    MYSQL_RES* res = mysql_store_result(g_conn);
    MYSQL_ROW row = mysql_fetch_row(res);
    double val = row && row[0] ? atof(row[0]) : 0;
    mysql_free_result(res);
    return val;
}

string getConfigString(const string& key) {
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT config_value FROM sys_config WHERE config_key='%s'", key.c_str());
    if (mysql_query(g_conn, sql)) return "";
    MYSQL_RES* res = mysql_store_result(g_conn);
    MYSQL_ROW row = mysql_fetch_row(res);
    string val = (row && row[0]) ? row[0] : "";
    mysql_free_result(res);
    return val;
}

double getDailyRecharged(const string& cardNo) {
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT IFNULL(SUM(amount),0) FROM transaction WHERE card_no='%s' AND type='recharge' AND DATE(time)=CURDATE()", cardNo.c_str());
    if (mysql_query(g_conn, sql)) return 0;
    MYSQL_RES* res = mysql_store_result(g_conn);
    MYSQL_ROW row = mysql_fetch_row(res);
    double total = row[0] ? atof(row[0]) : 0;
    mysql_free_result(res);
    return total;
}

double getDailyConsumed(const string& cardNo) {
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT IFNULL(SUM(amount),0) FROM transaction WHERE card_no='%s' AND type='consume' AND DATE(time)=CURDATE()", cardNo.c_str());
    if (mysql_query(g_conn, sql)) return 0;
    MYSQL_RES* res = mysql_store_result(g_conn);
    MYSQL_ROW row = mysql_fetch_row(res);
    double total = row[0] ? atof(row[0]) : 0;
    mysql_free_result(res);
    return total;
}

class CampusCardSystem {
private:
    bool cardExists(const string& cardNo) {
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT 1 FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return false;
        MYSQL_RES* res = mysql_store_result(g_conn);
        int cnt = mysql_num_rows(res);
        mysql_free_result(res);
        return cnt > 0;
    }
    int getCardStatus(const string& cardNo) {
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT status FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return -1;
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        int status = row ? atoi(row[0]) : -1;
        mysql_free_result(res);
        return status;
    }
public:
    json login(const string& username, const string& password) {
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT role FROM operator WHERE username='%s' AND password='%s'", username.c_str(), password.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "数据库错误"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        if (mysql_num_rows(res) == 0) return { {"error", "用户名或密码错误"} };
        MYSQL_ROW row = mysql_fetch_row(res);
        string role = row[0];
        mysql_free_result(res);
        addLog("登录系统", username);
        return { {"role", role}, {"message", "登录成功"} };
    }

    json listUsers() {
        vector<json> users;
        if (mysql_query(g_conn, "SELECT card_no, name, stu_id, department, phone, balance, status FROM user")) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            users.push_back({
                {"cardNo", row[0]}, {"name", row[1]}, {"stuId", row[2]},
                {"department", row[3]}, {"phone", row[4]}, {"balance", stod(row[5])},
                {"status", atoi(row[6])}
                });
        }
        mysql_free_result(res);
        return users;
    }

    json addUser(const string& cardNo, const string& name, const string& stuId, const string& department, const string& phone, double balance, int status, const string& operatorName) {
        if (cardExists(cardNo)) return { {"error", "卡号已存在"} };
        double defaultBal = getConfigDouble("default_balance");
        if (balance == 0) balance = defaultBal;
        char sql[512];
        snprintf(sql, sizeof(sql), "INSERT INTO user (card_no, name, stu_id, department, phone, balance, status) VALUES ('%s','%s','%s','%s','%s',%f,%d)",
            cardNo.c_str(), name.c_str(), stuId.c_str(), department.c_str(), phone.c_str(), balance, status);
        if (mysql_query(g_conn, sql)) return { {"error", "添加失败"} };
        addLog("添加用户 " + cardNo, operatorName);
        return { {"message", "添加成功"} };
    }

    json updateUser(const string& cardNo, const json& updates, const string& operatorName) {
        if (!cardExists(cardNo)) return { {"error", "卡号不存在"} };
        vector<string> setClauses;
        if (updates.contains("name")) setClauses.push_back("name='" + updates["name"].get<string>() + "'");
        if (updates.contains("stuId")) setClauses.push_back("stu_id='" + updates["stuId"].get<string>() + "'");
        if (updates.contains("department")) setClauses.push_back("department='" + updates["department"].get<string>() + "'");
        if (updates.contains("phone")) setClauses.push_back("phone='" + updates["phone"].get<string>() + "'");
        if (updates.contains("balance")) setClauses.push_back("balance=" + to_string(updates["balance"].get<double>()));
        if (updates.contains("status")) setClauses.push_back("status=" + to_string(updates["status"].get<int>()));
        if (setClauses.empty()) return { {"message", "无更新内容"} };
        string sql = "UPDATE user SET ";
        for (size_t i = 0; i < setClauses.size(); ++i) {
            sql += setClauses[i];
            if (i != setClauses.size() - 1) sql += ",";
        }
        sql += " WHERE card_no='" + cardNo + "'";
        if (mysql_query(g_conn, sql.c_str())) return { {"error", "更新失败"} };
        addLog("修改用户 " + cardNo, operatorName);
        return { {"message", "更新成功"} };
    }

    json deleteUser(const string& cardNo, const string& operatorName) {
        if (!cardExists(cardNo)) return { {"error", "卡号不存在"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "DELETE FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "删除失败"} };
        addLog("删除用户 " + cardNo, operatorName);
        return { {"message", "删除成功"} };
    }

    json recharge(const string& cardNo, double amount, const string& operatorName) {
        if (amount <= 0) return { {"error", "金额必须大于0"} };
        int status = getCardStatus(cardNo);
        if (status != 0) return { {"error", "卡片状态异常，无法充值"} };
        double dailyLimit = getConfigDouble("daily_recharge_limit");
        double dailyRecharged = getDailyRecharged(cardNo);
        if (dailyRecharged + amount > dailyLimit) return { {"error", "今日充值已达上限"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT balance FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "查询失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        double balance = atof(row[0]);
        mysql_free_result(res);
        double newBalance = balance + amount;
        snprintf(sql, sizeof(sql), "UPDATE user SET balance=%f WHERE card_no='%s'", newBalance, cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "充值失败"} };
        snprintf(sql, sizeof(sql), "INSERT INTO transaction (card_no, type, amount, merchant, time, operator_name) VALUES ('%s','recharge',%f,NULL,'%s','%s')",
            cardNo.c_str(), amount, getCurrentTime().c_str(), operatorName.c_str());
        mysql_query(g_conn, sql);
        addLog("用户 " + cardNo + " 充值 " + to_string(amount), operatorName);
        if (amount > 500) addLog("大额充值提醒：用户 " + cardNo + " 充值 " + to_string(amount) + " 元", operatorName);
        return { {"message", "充值成功", "newBalance", newBalance} };
    }

    json consume(const string& cardNo, double amount, const string& merchant, const string& operatorName) {
        if (amount <= 0) return { {"error", "金额必须大于0"} };
        int status = getCardStatus(cardNo);
        if (status != 0) return { {"error", "卡片状态异常"} };
        double singleLimit = getConfigDouble("single_consume_limit");
        if (amount > singleLimit) return { {"error", "单笔消费超过限额"} };
        double dailyLimit = getConfigDouble("daily_consume_limit");
        double dailyConsumed = getDailyConsumed(cardNo);
        if (dailyConsumed + amount > dailyLimit) return { {"error", "今日累计消费已达上限"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT balance FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "查询失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        double balance = atof(row[0]);
        mysql_free_result(res);
        if (balance < amount) return { {"error", "余额不足"} };
        double newBalance = balance - amount;
        snprintf(sql, sizeof(sql), "UPDATE user SET balance=%f WHERE card_no='%s'", newBalance, cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "消费失败"} };
        snprintf(sql, sizeof(sql), "INSERT INTO transaction (card_no, type, amount, merchant, time, operator_name) VALUES ('%s','consume',%f,'%s','%s','%s')",
            cardNo.c_str(), amount, merchant.c_str(), getCurrentTime().c_str(), operatorName.c_str());
        mysql_query(g_conn, sql);
        addLog("用户 " + cardNo + " 消费 " + to_string(amount) + " 于 " + merchant, operatorName);
        double warnLimit = getConfigDouble("large_consume_warning");
        if (amount > warnLimit) addLog("大额消费预警：用户 " + cardNo + " 消费 " + to_string(amount) + " 元", "system");
        return { {"message", "消费成功", "newBalance", newBalance} };
    }

    json getProductsByMerchant(const string& merchantName) {
        vector<json> products;
        char sql[512];
        snprintf(sql, sizeof(sql), "SELECT p.id, p.name, p.price FROM product p JOIN merchant m ON p.merchant_id=m.id WHERE m.name='%s'", merchantName.c_str());
        if (mysql_query(g_conn, sql)) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            products.push_back({ {"id", atoi(row[0])}, {"name", row[1]}, {"price", atof(row[2])} });
        }
        mysql_free_result(res);
        return products;
    }

    json getMerchants() {
        vector<json> merchants;
        if (mysql_query(g_conn, "SELECT name FROM merchant")) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            merchants.push_back({ {"name", row[0]} });
        }
        mysql_free_result(res);
        return merchants;
    }

    json queryUserInfo(const string& cardNo) {
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT card_no, name, stu_id, department, phone, balance, status FROM user WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "查询失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        if (mysql_num_rows(res) == 0) return { {"error", "用户不存在"} };
        MYSQL_ROW row = mysql_fetch_row(res);
        json user = {
            {"cardNo", row[0]}, {"name", row[1]}, {"stuId", row[2]},
            {"department", row[3]}, {"phone", row[4]}, {"balance", stod(row[5])},
            {"status", atoi(row[6])}
        };
        mysql_free_result(res);
        return user;
    }

    json queryTransactions(const string& cardNo, const string& type, const string& startTime, const string& endTime) {
        vector<json> trans;
        string sql = "SELECT type, amount, merchant, time, operator_name FROM transaction WHERE card_no='" + cardNo + "'";
        if (!type.empty()) sql += " AND type='" + type + "'";
        if (!startTime.empty()) sql += " AND time >= '" + startTime + "'";
        if (!endTime.empty()) sql += " AND time <= '" + endTime + "'";
        sql += " ORDER BY time DESC";
        if (mysql_query(g_conn, sql.c_str())) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            trans.push_back({ {"type", row[0]}, {"amount", stod(row[1])}, {"merchant", row[2] ? row[2] : ""}, {"time", row[3]}, {"operator", row[4]} });
        }
        mysql_free_result(res);
        return trans;
    }

    json lossCard(const string& cardNo, const string& operatorName) {
        if (getCardStatus(cardNo) != 0) return { {"error", "卡片状态异常"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "UPDATE user SET status=1 WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "挂失失败"} };
        snprintf(sql, sizeof(sql), "INSERT INTO card_event (card_no, event_type, operator) VALUES ('%s', 'loss', '%s')", cardNo.c_str(), operatorName.c_str());
        mysql_query(g_conn, sql);
        addLog("挂失卡片 " + cardNo, operatorName);
        return { {"message", "挂失成功"} };
    }

    json unlossCard(const string& cardNo, const string& operatorName) {
        if (getCardStatus(cardNo) != 1) return { {"error", "卡片未挂失"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "UPDATE user SET status=0 WHERE card_no='%s'", cardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "解挂失败"} };
        snprintf(sql, sizeof(sql), "INSERT INTO card_event (card_no, event_type, operator) VALUES ('%s', 'unloss', '%s')", cardNo.c_str(), operatorName.c_str());
        mysql_query(g_conn, sql);
        addLog("解挂卡片 " + cardNo, operatorName);
        return { {"message", "解挂成功"} };
    }

    json reissueCard(const string& oldCardNo, const string& newCardNo, const string& operatorName) {
        if (cardExists(newCardNo)) return { {"error", "新卡号已存在"} };
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT name, stu_id, department, phone, balance FROM user WHERE card_no='%s'", oldCardNo.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "旧卡不存在"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (!row) return { {"error", "旧卡不存在"} };
        string name = row[0], stuId = row[1], dep = row[2], phone = row[3];
        double balance = atof(row[4]);
        mysql_free_result(res);
        mysql_query(g_conn, "START TRANSACTION");
        snprintf(sql, sizeof(sql), "UPDATE user SET status=2 WHERE card_no='%s'", oldCardNo.c_str());
        if (mysql_query(g_conn, sql)) { mysql_query(g_conn, "ROLLBACK"); return { {"error", "旧卡注销失败"} }; }
        snprintf(sql, sizeof(sql), "INSERT INTO user (card_no, name, stu_id, department, phone, balance, status) VALUES ('%s','%s','%s','%s','%s',%f,0)",
            newCardNo.c_str(), name.c_str(), stuId.c_str(), dep.c_str(), phone.c_str(), balance);
        if (mysql_query(g_conn, sql)) { mysql_query(g_conn, "ROLLBACK"); return { {"error", "新卡创建失败"} }; }
        snprintf(sql, sizeof(sql), "INSERT INTO card_event (card_no, event_type, new_card_no, operator) VALUES ('%s', 'reissue', '%s', '%s')",
            oldCardNo.c_str(), newCardNo.c_str(), operatorName.c_str());
        mysql_query(g_conn, sql);
        mysql_query(g_conn, "COMMIT");
        addLog("补卡 " + oldCardNo + " -> " + newCardNo, operatorName);
        return { {"message", "补卡成功", "newCardNo", newCardNo, "balance", balance} };
    }

    json queryCardEvents(const string& cardNo, const string& eventType) {
        vector<json> events;
        string sql = "SELECT card_no, event_type, new_card_no, operator, create_time FROM card_event WHERE 1=1";
        if (!cardNo.empty()) sql += " AND card_no='" + cardNo + "'";
        if (!eventType.empty()) sql += " AND event_type='" + eventType + "'";
        sql += " ORDER BY create_time DESC";
        if (mysql_query(g_conn, sql.c_str())) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            events.push_back({ {"cardNo", row[0]}, {"eventType", row[1]}, {"newCardNo", row[2] ? row[2] : ""}, {"operator", row[3]}, {"time", row[4]} });
        }
        mysql_free_result(res);
        return events;
    }

    json queryLogs(const string& op, const string& start, const string& end, const string& keyword) {
        vector<json> logs;
        string sql = "SELECT action, operator, time FROM log WHERE 1=1";
        if (!op.empty()) sql += " AND operator='" + op + "'";
        if (!start.empty()) sql += " AND time >= '" + start + "'";
        if (!end.empty()) sql += " AND time <= '" + end + "'";
        if (!keyword.empty()) sql += " AND action LIKE '%" + keyword + "%'";
        sql += " ORDER BY time DESC";
        if (mysql_query(g_conn, sql.c_str())) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            logs.push_back({ {"action", row[0]}, {"operator", row[1]}, {"time", row[2]} });
        }
        mysql_free_result(res);
        return logs;
    }

    string exportLogsToCSV(const string& op, const string& start, const string& end, const string& keyword) {
        stringstream ss;
        ss << "操作内容,操作人,时间\n";
        string sql = "SELECT action, operator, time FROM log WHERE 1=1";
        if (!op.empty()) sql += " AND operator='" + op + "'";
        if (!start.empty()) sql += " AND time >= '" + start + "'";
        if (!end.empty()) sql += " AND time <= '" + end + "'";
        if (!keyword.empty()) sql += " AND action LIKE '%" + keyword + "%'";
        sql += " ORDER BY time DESC";
        if (mysql_query(g_conn, sql.c_str())) return ss.str();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            ss << "\"" << (row[0] ? row[0] : "") << "\",\"" << (row[1] ? row[1] : "") << "\",\"" << (row[2] ? row[2] : "") << "\"\n";
        }
        mysql_free_result(res);
        return ss.str();
    }

    json queryBills(const string& cardNo, const string& merchant, const string& start, const string& end, const string& type) {
        vector<json> bills;
        string sql = "SELECT t.card_no, u.name, t.type, t.amount, t.merchant, t.time, t.operator_name FROM transaction t JOIN user u ON t.card_no=u.card_no WHERE 1=1";
        if (!cardNo.empty()) sql += " AND t.card_no='" + cardNo + "'";
        if (!merchant.empty()) sql += " AND t.merchant='" + merchant + "'";
        if (!start.empty()) sql += " AND t.time >= '" + start + "'";
        if (!end.empty()) sql += " AND t.time <= '" + end + "'";
        if (!type.empty()) sql += " AND t.type='" + type + "'";
        sql += " ORDER BY t.time DESC";
        if (mysql_query(g_conn, sql.c_str())) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            bills.push_back({ {"cardNo", row[0]}, {"name", row[1]}, {"type", row[2]}, {"amount", stod(row[3])}, {"merchant", row[4] ? row[4] : ""}, {"time", row[5]}, {"operator", row[6]} });
        }
        mysql_free_result(res);
        return bills;
    }

    json dailySummary(const string& date) {
        char sql[512];
        snprintf(sql, sizeof(sql), "SELECT IFNULL(SUM(CASE WHEN type='recharge' THEN amount ELSE 0 END),0), IFNULL(SUM(CASE WHEN type='consume' THEN amount ELSE 0 END),0) FROM transaction WHERE DATE(time)='%s'", date.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "查询失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        double recharge = row[0] ? atof(row[0]) : 0, consume = row[1] ? atof(row[1]) : 0;
        mysql_free_result(res);
        return { {"date", date}, {"totalRecharge", recharge}, {"totalConsume", consume}, {"balance", recharge - consume} };
    }

    json cardStatistics() {
        char sql[256];
        int total = 0, normal = 0, loss = 0, cancel = 0, abnormal = 0;
        if (mysql_query(g_conn, "SELECT COUNT(*), SUM(status=0), SUM(status=1), SUM(status=2), SUM(status=3) FROM user")) return { {"error", "统计失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) { total = atoi(row[0]); normal = atoi(row[1]); loss = atoi(row[2]); cancel = atoi(row[3]); abnormal = atoi(row[4]); }
        mysql_free_result(res);
        return { {"total", total}, {"normal", normal}, {"loss", loss}, {"cancel", cancel}, {"abnormal", abnormal} };
    }

    json trendData(const string& period, const string& type) {
        string sql;
        if (period == "day") sql = "SELECT DATE(time), SUM(amount) FROM transaction WHERE type='" + type + "' AND time >= DATE_SUB(CURDATE(), INTERVAL 30 DAY) GROUP BY DATE(time) ORDER BY DATE(time)";
        else if (period == "week") sql = "SELECT YEARWEEK(time), SUM(amount) FROM transaction WHERE type='" + type + "' AND time >= DATE_SUB(CURDATE(), INTERVAL 12 WEEK) GROUP BY YEARWEEK(time) ORDER BY YEARWEEK(time)";
        else sql = "SELECT DATE_FORMAT(time,'%Y-%m'), SUM(amount) FROM transaction WHERE type='" + type + "' AND time >= DATE_SUB(CURDATE(), INTERVAL 12 MONTH) GROUP BY DATE_FORMAT(time,'%Y-%m') ORDER BY DATE_FORMAT(time,'%Y-%m')";
        vector<json> data;
        if (mysql_query(g_conn, sql.c_str())) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            data.push_back({ {"label", row[0]}, {"value", atof(row[1])} });
        }
        mysql_free_result(res);
        return data;
    }

    json topMerchants(int limit) {
        char sql[256];
        snprintf(sql, sizeof(sql), "SELECT merchant, SUM(amount) as total FROM transaction WHERE type='consume' GROUP BY merchant ORDER BY total DESC LIMIT %d", limit);
        vector<json> merchants;
        if (mysql_query(g_conn, sql)) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            merchants.push_back({ {"merchant", row[0]}, {"total", atof(row[1])} });
        }
        mysql_free_result(res);
        return merchants;
    }

    json inactiveCards() {
        int zeroBalance = 0, inactive = 0;
        if (mysql_query(g_conn, "SELECT COUNT(*) FROM user WHERE balance=0 AND status=0")) return { {"error","查询失败"} };
        MYSQL_RES* res = mysql_store_result(g_conn); MYSQL_ROW row = mysql_fetch_row(res); zeroBalance = row ? atoi(row[0]) : 0; mysql_free_result(res);
        if (mysql_query(g_conn, "SELECT COUNT(DISTINCT card_no) FROM user WHERE card_no NOT IN (SELECT DISTINCT card_no FROM transaction WHERE time > DATE_SUB(NOW(), INTERVAL 90 DAY)) AND status=0")) return { {"error","查询失败"} };
        res = mysql_store_result(g_conn); row = mysql_fetch_row(res); inactive = row ? atoi(row[0]) : 0; mysql_free_result(res);
        return { {"zeroBalanceCount", zeroBalance}, {"inactiveCount", inactive} };
    }

    json getSystemConfig() {
        vector<json> configs;
        if (mysql_query(g_conn, "SELECT config_key, config_value, description FROM sys_config")) return json::array();
        MYSQL_RES* res = mysql_store_result(g_conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            configs.push_back({ {"key", row[0]}, {"value", row[1]}, {"desc", row[2]} });
        }
        mysql_free_result(res);
        return configs;
    }

    json updateSystemConfig(const string& key, const string& value, const string& operatorName) {
        char sql[256];
        snprintf(sql, sizeof(sql), "UPDATE sys_config SET config_value='%s' WHERE config_key='%s'", value.c_str(), key.c_str());
        if (mysql_query(g_conn, sql)) return { {"error", "更新失败"} };
        addLog("修改系统配置 " + key + "=" + value, operatorName);
        return { {"message", "更新成功"} };
    }

    string backupDatabase(const string& path) {
        string cmd = "mysqldump -u root -pfht190304 campus_card > " + path;
        int ret = system(cmd.c_str());
        if (ret == 0) { addLog("数据库备份成功: " + path, "system"); return "备份成功"; }
        else return "备份失败";
    }
};

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    g_conn = mysql_init(nullptr);
    if (!g_conn) { cerr << "mysql_init 失败" << endl; return 1; }
    if (!mysql_real_connect(g_conn, "127.0.0.1", "root", "fht190304", "campus_card", 3306, nullptr, 0)) {
        cerr << "数据库连接失败: " << mysql_error(g_conn) << endl; return 1;
    }
    mysql_set_character_set(g_conn, "utf8mb4");

    CampusCardSystem system;

    httplib::Server svr;

    svr.Options("/api/(.*)", [](const httplib::Request&, httplib::Response& res) { res = options_response(); });

    svr.Post("/api/login", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.login(body.value("username", ""), body.value("password", "")));
        });

    svr.Get("/api/users", [&system](const httplib::Request&, httplib::Response& res) { res = json_response(system.listUsers()); });

    svr.Post("/api/users", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.addUser(body.value("cardNo", ""), body.value("name", ""), body.value("stuId", ""), body.value("department", ""), body.value("phone", ""), body.value("balance", 0.0), body.value("status", 0), body.value("operator", "system")));
        });

    svr.Put(R"(/api/users/(\w+))", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.updateUser(req.matches[1], body, body.value("operator", "system")));
        });

    svr.Delete(R"(/api/users/(\w+))", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.deleteUser(req.matches[1], body.value("operator", "system")));
        });

    svr.Post("/api/recharge", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.recharge(body.value("cardNo", ""), body.value("amount", 0.0), body.value("operator", "system")));
        });

    svr.Post("/api/consume", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.consume(body.value("cardNo", ""), body.value("amount", 0.0), body.value("merchant", ""), body.value("operator", "system")));
        });

    svr.Get("/api/merchants", [&system](const httplib::Request&, httplib::Response& res) { res = json_response(system.getMerchants()); });

    svr.Get("/api/products", [&system](const httplib::Request& req, httplib::Response& res) {
        string merchant = req.get_param_value("merchant");
        if (merchant.empty()) { res.status = 400; res.body = "{\"error\":\"missing merchant\"}"; return; }
        res = json_response(system.getProductsByMerchant(merchant));
        });

    svr.Get(R"(/api/user/(\w+))", [&system](const httplib::Request& req, httplib::Response& res) {
        res = json_response(system.queryUserInfo(req.matches[1]));
        });

    svr.Get(R"(/api/transactions/(\w+))", [&system](const httplib::Request& req, httplib::Response& res) {
        string cardNo = req.matches[1];
        string type = req.get_param_value("type");
        string start = req.get_param_value("start");
        string end = req.get_param_value("end");
        res = json_response(system.queryTransactions(cardNo, type, start, end));
        });

    svr.Post("/api/loss", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.lossCard(body.value("cardNo", ""), body.value("operator", "system")));
        });

    svr.Post("/api/unloss", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.unlossCard(body.value("cardNo", ""), body.value("operator", "system")));
        });

    svr.Post("/api/reissue", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.reissueCard(body.value("oldCardNo", ""), body.value("newCardNo", ""), body.value("operator", "system")));
        });

    svr.Get("/api/card_events", [&system](const httplib::Request& req, httplib::Response& res) {
        string cardNo = req.get_param_value("cardNo");
        string eventType = req.get_param_value("eventType");
        res = json_response(system.queryCardEvents(cardNo, eventType));
        });

    svr.Get("/api/logs", [&system](const httplib::Request& req, httplib::Response& res) {
        string op = req.get_param_value("operator");
        string start = req.get_param_value("start");
        string end = req.get_param_value("end");
        string keyword = req.get_param_value("keyword");
        res = json_response(system.queryLogs(op, start, end, keyword));
        });

    svr.Get("/api/logs/export", [&system](const httplib::Request& req, httplib::Response& res) {
        string op = req.get_param_value("operator");
        string start = req.get_param_value("start");
        string end = req.get_param_value("end");
        string keyword = req.get_param_value("keyword");
        string csv = system.exportLogsToCSV(op, start, end, keyword);
        res.set_content(csv, "text/csv");
        res.set_header("Content-Disposition", "attachment; filename=logs.csv");
        });

    svr.Get("/api/bills", [&system](const httplib::Request& req, httplib::Response& res) {
        string cardNo = req.get_param_value("cardNo");
        string merchant = req.get_param_value("merchant");
        string start = req.get_param_value("start");
        string end = req.get_param_value("end");
        string type = req.get_param_value("type");
        res = json_response(system.queryBills(cardNo, merchant, start, end, type));
        });

    svr.Get("/api/daily_summary", [&system](const httplib::Request& req, httplib::Response& res) {
        string date = req.get_param_value("date");
        if (date.empty()) {
            time_t t = time(nullptr); tm tm; localtime_s(&tm, &t); char buf[11]; strftime(buf, sizeof(buf), "%Y-%m-%d", &tm); date = buf;
        }
        res = json_response(system.dailySummary(date));
        });

    svr.Get("/api/card_stats", [&system](const httplib::Request&, httplib::Response& res) { res = json_response(system.cardStatistics()); });

    svr.Get("/api/trend", [&system](const httplib::Request& req, httplib::Response& res) {
        string period = req.get_param_value("period");
        if (period.empty()) period = "day";
        string type = req.get_param_value("type");
        if (type.empty()) type = "recharge";
        res = json_response(system.trendData(period, type));
        });

    svr.Get("/api/top_merchants", [&system](const httplib::Request& req, httplib::Response& res) {
        string limitStr = req.get_param_value("limit");
        int limit = limitStr.empty() ? 5 : stoi(limitStr);
        res = json_response(system.topMerchants(limit));
        });

    svr.Get("/api/inactive_cards", [&system](const httplib::Request&, httplib::Response& res) { res = json_response(system.inactiveCards()); });

    svr.Get("/api/config", [&system](const httplib::Request&, httplib::Response& res) { res = json_response(system.getSystemConfig()); });

    svr.Post("/api/config", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        res = json_response(system.updateSystemConfig(body.value("key", ""), body.value("value", ""), body.value("operator", "system")));
        });

    svr.Post("/api/backup", [&system](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        string msg = system.backupDatabase(body.value("path", "backup.sql"));
        res = json_response({ {"message", msg} });
        });

    string port = getConfigString("server_port");
    int portNum = port.empty() ? 8080 : stoi(port);
    cout << "Server listening on http://localhost:" << portNum << endl;
    svr.listen("0.0.0.0", portNum);

    mysql_close(g_conn);
    return 0;
}