#include "order.h"

int Order::globalCounter = 0;

Order::Order(const std::vector<OrderItem>& items)
    : items(items)
{
    createdAt = QDateTime::currentDateTime();
    static QDate currentDay = createdAt.date();
    if (createdAt.date() != currentDay) {
        currentDay = createdAt.date();
        globalCounter = 0;
    }
    id = QString("%1%2")
            .arg(createdAt.toString("yyyyMMdd"))
            .arg(++globalCounter, 3, 10, QChar('0'));
}
