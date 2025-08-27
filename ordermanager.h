#ifndef ORDERMANAGER_H
#define ORDERMANAGER_H

#include <vector>
#include <memory> //智能指针
#include "order.h"
#include <QString>

class OrderManager
{
public:
    //添加订单（使用智能指针）
    void addOrder(std::unique_ptr<Order> order);

    //获取所有订单详情
    std::string getAllOrdersDetails() const;

    //统计当日总收入
    double getTotalRevenue() const;

    //统计堂食/外卖订单数量和收入
    void getOrderStats(int& dineInCount,double& dineInRevenue,
                       int& takeOutCount,double& takeOutRevenue) const;

    // 获取当日流水综合视图（时间、单号、类型、价格 + 汇总）
    std::string getTodaySummaryCombined() const;
    // 获取今日堂食流水
    std::string getTodayDineInSummary() const;
    // 获取今日外卖流水
    std::string getTodayTakeOutSummary() const;

    // 获取历史订单综合视图（时间、单号、类型、价格 + 总收入）
    std::string getHistorySummaryCombined() const;

    // 按单号查询订单详情（未找到返回空字符串）
    std::string getDetailsById(const QString& orderId) const;

    // 持久化：加载当日订单（从 orders_yyyyMMdd.csv）
    void loadTodayFromFile();
    // JSON：写入一单到 orders_yyyyMMdd.json（完整明细）
    void appendOrderToTodayJson(const Order& order) const;
    // JSON：读取当日文件，重建内存订单（可选简化为只读展示）
    void loadTodayFromJson();

private:
    QString getTodayOrdersFilePath() const;
    void appendOrderToTodayFile(const Order& order) const;
    std::vector<std::unique_ptr<Order>> orders;
};

#endif // ORDERMANAGER_H
