#ifndef DINEINORDER_H
#define DINEINORDER_H
#include "order.h"

class DineInOrder : public Order
{
public:
    //构造函数：接收菜品列表，设置订单类型为堂食
    DineInOrder(const std::vector<OrderItem>& items);

    //重写：计算堂食总价（满100打9折）
    double calculateTotal() const override;

    //重写：获取堂食订单详情
    std::string getDetails() const override;
};

#endif // DINEINORDER_H
