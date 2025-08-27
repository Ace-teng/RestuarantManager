#include "dineinorder.h"
#include <sstream>
#include <iomanip>


DineInOrder::DineInOrder(const std::vector<OrderItem>& items)
    :Order(items)
{
    type = OrderType::DineIn;
}


//计算堂食总价
double DineInOrder::calculateTotal() const{
    double subtotal = 0.0;
    for(const auto& it : items){
        subtotal += it.dish.getPrice() * it.quantity;
    }
    if(subtotal >= 100){
        return subtotal*0.9;
    }
    return subtotal;
}

//获取订单详情（字符串形式，用于控制台输出）
std::string DineInOrder::getDetails() const{
    std::stringstream ss;
    ss << "【堂食订单】\n";
    ss << "单号：" << id.toStdString() << "\n";
    ss << "时间：" << createdAt.toString("yyyy-MM-dd HH:mm:ss").toStdString() << "\n";
    ss << "菜品：\n";
    ss << std::fixed << std::setprecision(1);
    for(const auto& it:items){
        ss << "-"<<it.dish.getName().toStdString()
           << " x"<<it.quantity
           << "："<< it.dish.getPrice() << "元/份\n";
    }
    double rawSubtotal = 0.0;
    for(const auto& it:items){ rawSubtotal += it.dish.getPrice() * it.quantity; }
    const bool hasDiscount = rawSubtotal >= 100.0;
    const double discountRate = hasDiscount ? 0.9 : 1.0;
    const double discountAmount = hasDiscount ? (rawSubtotal * (1.0 - discountRate)) : 0.0;
    const double finalPay = rawSubtotal * discountRate;

    ss << "原价：" << rawSubtotal << "元\n";
    if (hasDiscount) {
        ss << "折扣：9折（优惠" << discountAmount << "元）\n";
    } else {
        ss << "折扣：无\n";
    }
    ss << "实付：" << finalPay << "元\n";
    return ss.str();
}

















