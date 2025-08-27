#ifndef ORDER_H
#define ORDER_H

#include <vector>
#include "dish.h"
#include <QString>
#include <QDateTime>

enum class OrderType{ DineIn,TakeOut};

// 单个订单项：菜品 + 数量
struct OrderItem
{
    Dish dish;
    int quantity;
    OrderItem(const Dish& d, int q) : dish(d), quantity(q) {}
};

class Order
{
public:
    //构造函数：接受菜品列表
    Order(const std::vector<OrderItem>& items);
    virtual ~Order() = default;
    //计算总价
    virtual double calculateTotal() const = 0;
    //获取订单详情
    virtual std::string getDetails() const = 0;
    //获取订单类型(堂食/外卖)
    OrderType getType() const {return type;}
    // 获取订单号
    const QString& getId() const { return id; }
    // 获取创建时间
    QDateTime getCreatedAt() const { return createdAt; }
    // 获取订单项（只读）
    const std::vector<OrderItem>& getItems() const { return items; }
    // 设置（用于从文件恢复）
    void setId(const QString& value) { id = value; }
    void setCreatedAt(const QDateTime& dt) { createdAt = dt; }

protected:
    std::vector<OrderItem> items;
    OrderType type;
    QString id;
    QDateTime createdAt;
    static int globalCounter;

};

#endif // ORDER_H
