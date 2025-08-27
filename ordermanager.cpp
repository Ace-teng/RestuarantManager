#include "ordermanager.h"
#include <sstream>
#include <QDate>
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>


void OrderManager::addOrder(std::unique_ptr<Order> order)
{
    // 先保存到内存
    orders.push_back(std::move(order));  // 转移智能指针所有权
    // 追加写入当日文件
    appendOrderToTodayFile(*orders.back());
    appendOrderToTodayJson(*orders.back());
}


std::string OrderManager::getAllOrdersDetails() const {
    std::stringstream ss;
    ss << "===== 当日订单汇总 =====" << "\n";
    for (size_t i = 0; i < orders.size(); ++i) {
        ss << "【订单" << (i + 1) << "】\n" << orders[i]->getDetails() << "\n";
    }
    return ss.str();
}

std::string OrderManager::getDetailsById(const QString& orderId) const {
    for (const auto& order : orders) {
        if (order->getId() == orderId) {
            return order->getDetails();
        }
    }
    return std::string();
}

QString OrderManager::getTodayOrdersFilePath() const {
    QString base = QCoreApplication::applicationDirPath();
    QString date = QDate::currentDate().toString("yyyyMMdd");
    return base + "/orders_" + date + ".csv";
}

void OrderManager::appendOrderToTodayFile(const Order& order) const {
    QFile f(getTodayOrdersFilePath());
    bool exists = f.exists();
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
    QTextStream out(&f);
    if (!exists) {
        out << "id,created_at,type,amount\n";
    }
    out << order.getId() << ","
        << order.getCreatedAt().toString("yyyy-MM-dd HH:mm:ss") << ","
        << (order.getType() == OrderType::DineIn ? "DineIn" : "TakeOut") << ","
        << order.calculateTotal() << "\n";
}

void OrderManager::loadTodayFromFile() {
    QFile f(getTodayOrdersFilePath());
    if (!f.exists()) return;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&f);
    QString header = in.readLine();
    Q_UNUSED(header);
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;
        const QStringList parts = line.split(',');
        if (parts.size() < 4) continue;
        // 仅用于展示汇总/查询，不反建菜品明细；此处可选实现完全恢复
        // 跳过恢复到内存，避免重复累加。文件用于外部查看或持久存档。
    }
}

void OrderManager::appendOrderToTodayJson(const Order& order) const {
    QString base = QCoreApplication::applicationDirPath();
    QString path = base + "/orders_" + QDate::currentDate().toString("yyyyMMdd") + ".json";
    // 读现有JSON
    QJsonArray arr;
    QFile rf(path);
    if (rf.exists() && rf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        auto doc = QJsonDocument::fromJson(rf.readAll());
        if (doc.isArray()) arr = doc.array();
    }
    // 构造条目
    QJsonObject obj;
    obj["id"] = order.getId();
    obj["created_at"] = order.getCreatedAt().toString("yyyy-MM-dd HH:mm:ss");
    obj["type"] = (order.getType() == OrderType::DineIn ? "DineIn" : "TakeOut");
    if (order.getType() == OrderType::TakeOut) {
        // 无法直接取距离；此处省略，详细信息已在 getDetails 中涵盖。
    }
    // 明细
    QJsonArray items;
    for (const auto& it : order.getItems()) {
        QJsonObject oi;
        oi["dish_id"] = it.dish.getId();
        oi["name"] = it.dish.getName();
        oi["price"] = it.dish.getPrice();
        oi["quantity"] = it.quantity;
        items.append(oi);
    }
    obj["items"] = items;
    obj["amount"] = order.calculateTotal();

    arr.append(obj);
    // 写回
    QFile wf(path);
    if (wf.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QJsonDocument outDoc(arr);
        wf.write(outDoc.toJson());
    }
}

void OrderManager::loadTodayFromJson() {
    QString base = QCoreApplication::applicationDirPath();
    QString path = base + "/orders_" + QDate::currentDate().toString("yyyyMMdd") + ".json";
    QFile f(path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    auto doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isArray()) return;
    QJsonArray arr = doc.array();
    // 为避免重复加载，当前实现只用于外部可读展示，不重建到内存 orders（否则需反序列化到 DineIn/TakeOut）。
}

double OrderManager::getTotalRevenue() const {
    double total = 0.0;
    for (const auto& order : orders) {
        total += order->calculateTotal();
    }
    return total;
}

void OrderManager::getOrderStats(int& dineInCount, double& dineInRevenue,
                                int& takeOutCount, double& takeOutRevenue) const {
    dineInCount = dineInRevenue = takeOutCount = takeOutRevenue = 0;
    for (const auto& order : orders) {
        if (order->getType() == OrderType::DineIn) {
            dineInCount++;
            dineInRevenue += order->calculateTotal();
        } else {
            takeOutCount++;
            takeOutRevenue += order->calculateTotal();
        }
    }
}

std::string OrderManager::getTodaySummaryCombined() const {
    std::stringstream ss;
    ss << "===== 今日流水 =====\n";
    double total = 0.0;
    int index = 0;
    const QDate today = QDate::currentDate();
    int dineInCount = 0, takeOutCount = 0;
    double dineInRevenue = 0.0, takeOutRevenue = 0.0;

    for (const auto& order : orders) {
        if (order->getCreatedAt().date() != today) continue;
        index++;
        total += order->calculateTotal();
        if (order->getType() == OrderType::DineIn) {
            dineInCount++; dineInRevenue += order->calculateTotal();
        } else { takeOutCount++; takeOutRevenue += order->calculateTotal(); }

        ss << "[" << index << "] ";
        ss << order->getCreatedAt().toString("HH:mm:ss").toStdString() << " ";
        ss << order->getId().toStdString() << " ";
        ss << (order->getType() == OrderType::DineIn ? "堂食" : "外卖");
        ss << " 金额：" << order->calculateTotal() << "元\n";
    }

    ss << "—— 分类统计 ——\n";
    ss << "堂食：" << dineInCount << " 单，收入 " << dineInRevenue << " 元\n";
    ss << "外卖：" << takeOutCount << " 单，收入 " << takeOutRevenue << " 元\n";
    ss << "今日总收入：" << total << " 元\n";
    return ss.str();
}

static std::string buildFilteredTodaySummary(const std::vector<std::unique_ptr<Order>>& orders,
                                             OrderType type) {
    std::stringstream ss;
    double total = 0.0;
    int index = 0;
    const QDate today = QDate::currentDate();
    for (const auto& order : orders) {
        if (order->getCreatedAt().date() != today) continue;
        if (order->getType() != type) continue;
        index++;
        double amount = order->calculateTotal();
        total += amount;
        ss << "[" << index << "] "
           << order->getCreatedAt().toString("HH:mm:ss").toStdString() << " "
           << order->getId().toStdString() << " 金额：" << amount << "元\n";
    }
    if (index == 0) return std::string();
    ss << (type == OrderType::DineIn ? "堂食" : "外卖") << "合计：" << total << " 元\n";
    return ss.str();
}

std::string OrderManager::getTodayDineInSummary() const {
    return buildFilteredTodaySummary(orders, OrderType::DineIn);
}

std::string OrderManager::getTodayTakeOutSummary() const {
    return buildFilteredTodaySummary(orders, OrderType::TakeOut);
}

std::string OrderManager::getHistorySummaryCombined() const {
    std::stringstream ss;
    ss << "===== 历史订单 =====\n";
    double total = 0.0;
    int index = 0;
    int dineInCount = 0, takeOutCount = 0;
    double dineInRevenue = 0.0, takeOutRevenue = 0.0;

    for (const auto& order : orders) {
        index++;
        double amount = order->calculateTotal();
        total += amount;
        if (order->getType() == OrderType::DineIn) {
            dineInCount++; dineInRevenue += amount;
        } else { takeOutCount++; takeOutRevenue += amount; }

        ss << "[" << index << "] ";
        ss << order->getCreatedAt().toString("yyyy-MM-dd HH:mm:ss").toStdString() << " ";
        ss << order->getId().toStdString() << " ";
        ss << (order->getType() == OrderType::DineIn ? "堂食" : "外卖");
        ss << " 金额：" << amount << "元\n";
    }

    ss << "—— 分类统计 ——\n";
    ss << "堂食：" << dineInCount << " 单，收入 " << dineInRevenue << " 元\n";
    ss << "外卖：" << takeOutCount << " 单，收入 " << takeOutRevenue << " 元\n";
    ss << "累计总收入：" << total << " 元\n";
    return ss.str();
}
