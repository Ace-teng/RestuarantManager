#include "takeoutorder.h"
#include <sstream>
#include <iomanip>

TakeOutOrder::TakeOutOrder(const std::vector<OrderItem>& items, double distance)
    :Order(items), distance(distance)
{
    type = OrderType::TakeOut;  // 设置订单类型为外卖
}

// 计算运费（按距离分段）
double TakeOutOrder::getDeliveryFee() const{
    if(distance < 3){
        return 7.0;
    }
    else if(distance <= 5){
        return 10.0;
    }else{
        return 15.0;
    }
}

//计算外面总价：菜品价格＋运费
double TakeOutOrder::calculateTotal() const{
    double subtotal = 0.0;
    for (const auto& it : items) {
        subtotal += it.dish.getPrice() * it.quantity;
      }
      return subtotal + getDeliveryFee();
}


// 获取订单详情
std::string TakeOutOrder::getDetails() const {
    std::stringstream ss;
    ss << "【外卖订单】\n";
    ss << "单号：" << id.toStdString() << "\n";
    ss << "时间：" << createdAt.toString("yyyy-MM-dd HH:mm:ss").toStdString() << "\n";
    ss << "菜品：\n";
    ss << std::fixed << std::setprecision(1);
    for (const auto& it : items) {
        ss << "  - " << it.dish.getName().toStdString()
           << " x" << it.quantity
           << "：" << it.dish.getPrice() << "元/份\n";
    }
    double rawSubtotal = 0.0;
    for (const auto& it : items) { rawSubtotal += it.dish.getPrice() * it.quantity; }
    const double fee = getDeliveryFee();
    const double finalPay = rawSubtotal + fee;

    ss << "菜品总价：" << rawSubtotal << "元\n";
    ss << "折扣：无\n";
    ss << "配送距离：" << std::setprecision(1) << distance << "公里，运费：" << fee << "元\n";
    ss << "实付：" << finalPay << "元\n";
    return ss.str();
}















