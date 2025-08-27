#ifndef TAKEOUTORDER_H
#define TAKEOUTORDER_H

#include "order.h"

class TakeOutOrder : public Order
{
public:
    //依旧是构造函数
    TakeOutOrder(const std::vector<OrderItem>& items,double distance);

    // 重写：计算外卖总价（含运费）
    double calculateTotal() const override;

    // 重写：获取外卖订单详情
    std::string getDetails() const override;

private:
    double distance;
    double getDeliveryFee() const;
};

#endif // TAKEOUTORDER_H
