#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QStringList>
#include <QHeaderView>
#include <QListWidget>
#include <QAbstractItemView>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>
#include <QMenu>
#include <QPixmap>
#include <QIcon>
#include <QSet>
#include <QFileDialog>
void MainWindow::refreshMenuList(){
    ui->listWidget_Menu->clear();
    for (const auto& dish : menu) {
        QListWidgetItem* item = new QListWidgetItem(
            QString("%1（%2 元）").arg(dish.getName()).arg(dish.getPrice(), 0, 'f', 1)
        );
        if (!dish.getImagePath().isEmpty()) {
            QPixmap pix(dish.getImagePath());
            if (!pix.isNull()) {
                item->setIcon(QIcon(pix.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            }
        }
        ui->listWidget_Menu->addItem(item);
    }
}

void MainWindow::saveMenuToFile(){
    QString base = QCoreApplication::applicationDirPath();
    QString menuFile = base + "/menu.csv";
    QFile f(menuFile);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "保存菜单", "无法打开菜单文件进行写入。");
        return;
    }
    QTextStream out(&f);
    out << "id,name,price,imagePath\n";
    QSet<QString> seenNames;
    for (const auto& d : menu) {
        QString n = d.getName().trimmed();
        if (n.isEmpty()) continue;
        if (seenNames.contains(n.toLower())) continue; // 去重
        seenNames.insert(n.toLower());
        out << d.getId() << "," << n << "," << d.getPrice() << "," << d.getImagePath() << "\n";
    }
    QMessageBox::information(this, "保存菜单", "已保存到 menu.csv。");
}

void MainWindow::reloadMenuFromFile(){
    menu.clear();
    QString base = QCoreApplication::applicationDirPath();
    QString menuFile = base + "/menu.csv";
    QFile f(menuFile);
    if (!f.exists()) {
        // 若文件不存在，提示用户右键添加并保存
        return;
    }
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&f);
    QString header = in.readLine(); Q_UNUSED(header);
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;
        QStringList parts = line.split(',');
        if (parts.size() >= 4) {
            QString id = parts[0].trimmed();
            QString name = parts[1].trimmed();
            double price = parts[2].trimmed().toDouble();
            QString image = parts[3].trimmed();
            menu.push_back(Dish(name, price, image, id));
        } else if (parts.size() >= 3) {
            QString name = parts[0].trimmed();
            double price = parts[1].trimmed().toDouble();
            QString image = parts[2].trimmed();
            menu.push_back(Dish(name, price, image));
        } else if (parts.size() >= 2) {
            QString name = parts[0].trimmed();
            double price = parts[1].trimmed().toDouble();
            menu.push_back(Dish(name, price));
        }
    }
}

void MainWindow::onMenuAddDish(){
    bool ok1=false, ok2=false;
    QString name = QInputDialog::getText(this, "添加菜品", "菜名：", QLineEdit::Normal, "", &ok1);
    if (!ok1 || name.trimmed().isEmpty()) return;
    double price = QInputDialog::getDouble(this, "添加菜品", "价格：", 0.0, 0.0, 99999.0, 1, &ok2);
    if (!ok2) return;
    if (price < 0.0) {
        QMessageBox::warning(this, "添加菜品", "价格不能为负数。");
        return;
    }
    if (dishNameExists(name.trimmed())) {
        QMessageBox::warning(this, "添加菜品", "已存在同名菜品，请更换名称或先删除原有条目。");
        return;
    }
    QString imgPath = QFileDialog::getOpenFileName(this, "选择菜品图片", QCoreApplication::applicationDirPath(),
                                                   "图片文件 (*.png *.jpg *.jpeg *.bmp);;所有文件 (*.*)");
    menu.push_back(Dish(name.trimmed(), price, imgPath));
    refreshMenuList();
}

void MainWindow::onMenuRemoveDish(){
    int row = ui->listWidget_Menu->currentRow();
    if (row < 0 || row >= (int)menu.size()) {
        QMessageBox::warning(this, "删除菜品", "请先选择要删除的菜品。");
        return;
    }
    menu.erase(menu.begin() + row);
    refreshMenuList();
}

bool MainWindow::dishNameExists(const QString& name) const{
    for (const auto& d : menu) {
        if (d.getName().compare(name, Qt::CaseInsensitive) == 0) return true;
    }
    return false;
}

#include "dineinorder.h"
#include "takeoutorder.h"

//构造函数：初始化ui，加载菜品，绑定信号槽
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    ,currentDistance(3.0)
{
    ui->setupUi(this);
    setWindowTitle("餐厅订单系统");
    statusBar()->showMessage("就绪");

    //初始化表格
    initOrderTable();
    //加载菜品到左侧菜单列表
    loadMenu();
    //绑定信号槽
    connectSignals();
    // 启动时加载当日订单文件（用于外部已存在记录的情况）
    orderManager.loadTodayFromFile();
    orderManager.loadTodayFromJson();
}

MainWindow::~MainWindow()
{
    delete ui;
}



void MainWindow::initOrderTable(){
    //问问题

    //设置表格列数和列名
    ui->tableWidget_Order->setColumnCount(4);
    QStringList headers = {"菜品","数量","单价","小计"};
    ui->tableWidget_Order->setHorizontalHeaderLabels(headers);

    //表格属性设置
    ui->tableWidget_Order->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);  // 列宽自适应
    ui->tableWidget_Order->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    ui->tableWidget_Order->setSelectionBehavior(QAbstractItemView::SelectRows);  // 整行选中
    ui->tableWidget_Order->setAlternatingRowColors(true);  // 隔行变色

}

//加载菜品到左侧菜单列表
void MainWindow::loadMenu(){
    reloadMenuFromFile();
    refreshMenuList();
    //这里的%1是什么意思
}


void MainWindow::connectSignals(){
    // 1. 添加菜品按钮
        connect(ui->pushButton_Add, &QPushButton::clicked, this, &MainWindow::onAddDishClicked);

        // 2. 删除菜品按钮
        connect(ui->pushButton_Remove, &QPushButton::clicked, this, &MainWindow::onRemoveDishClicked);

        // 3. 提交订单按钮
        connect(ui->pushButton_Submit, &QPushButton::clicked, this, &MainWindow::onSubmitOrderClicked);


        // 4. 外卖单选按钮：显示/隐藏距离输入框
         // connect(ui->radioButton_TakeOut, &QRadioButton::toggled,
           //       ui->widget_Distance, &QWidget::setVisible);

        // 5. 允许双击表格数量列修改数量（增强交互）
        connect(ui->tableWidget_Order, &QTableWidget::itemDoubleClicked,
                this, &MainWindow::onTableItemDoubleClicked);
        // 6. 监听数量更改，实时更新小计与总价
        connect(ui->tableWidget_Order, &QTableWidget::itemChanged,
                this, &MainWindow::onOrderItemChanged);
        // 7. 外卖单选切换显示距离
        connect(ui->radioButton_TakeOut, &QRadioButton::toggled,
                ui->widget_Distance, &QWidget::setVisible);
        ui->widget_Distance->setVisible(ui->radioButton_TakeOut->isChecked());

        // 8. 菜单：查看今日订单
        connect(ui->actionview_today, &QAction::triggered,
                this, &MainWindow::onViewTodayTriggered);
        // 9. 菜单：查看历史订单
        connect(ui->actionview_history, &QAction::triggered,
                this, &MainWindow::onViewHistoryTriggered);
        // 文件：新建、退出
        connect(ui->actionnew_file, &QAction::triggered,
                this, &MainWindow::onNewFileTriggered);
        connect(ui->actionexit, &QAction::triggered,
                this, &MainWindow::onExitTriggered);

        // 右键菜单或临时快捷方式：允许在菜单列表里添加/删除并保存
        ui->listWidget_Menu->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(ui->listWidget_Menu, &QListWidget::customContextMenuRequested, this, [this](const QPoint& pos){
            QMenu menuPopup(this);
            QAction* addAct = menuPopup.addAction("添加菜品...");
            QAction* removeAct = menuPopup.addAction("删除选中菜品");
            QAction* saveAct = menuPopup.addAction("保存菜单");
            QAction* reloadAct = menuPopup.addAction("从文件重载");
            QAction* chosen = menuPopup.exec(ui->listWidget_Menu->viewport()->mapToGlobal(pos));
            if (!chosen) return;
            if (chosen == addAct) onMenuAddDish();
            else if (chosen == removeAct) onMenuRemoveDish();
            else if (chosen == saveAct) saveMenuToFile();
            else if (chosen == reloadAct) { menu.clear(); reloadMenuFromFile(); refreshMenuList(); }
        });

        // 顶部菜单栏：菜单管理
        QMenu* menuManage = new QMenu("菜单", this);
        QAction* mAdd = menuManage->addAction("添加菜品...");
        QAction* mRemove = menuManage->addAction("删除选中菜品");
        QAction* mSave = menuManage->addAction("保存菜单");
        QAction* mReload = menuManage->addAction("从文件重载");
        ui->menubar->addMenu(menuManage);

        connect(mAdd, &QAction::triggered, this, &MainWindow::onMenuAddDish);
        connect(mRemove, &QAction::triggered, this, &MainWindow::onMenuRemoveDish);
        connect(mSave, &QAction::triggered, this, &MainWindow::saveMenuToFile);
        connect(mReload, &QAction::triggered, this, [this]{ menu.clear(); reloadMenuFromFile(); refreshMenuList(); });
        // 顶部菜单栏：今日流水（堂食/外卖）
        QMenu* menuToday = new QMenu("今日", this);
        QAction* aDine = menuToday->addAction("堂食流水");
        QAction* aTake = menuToday->addAction("外卖流水");
        ui->menubar->addMenu(menuToday);
        connect(aDine, &QAction::triggered, this, &MainWindow::onViewTodayDineIn);
        connect(aTake, &QAction::triggered, this, &MainWindow::onViewTodayTakeOut);
        // 10. 菜单：按单号查询（复用“查看历史订单”菜单，弹输入框）
        // 如需单独菜单，可在 .ui 添加 actionsearch_by_id 并连接到同一槽

}


void MainWindow::updateOrderTable(){
    updatingTable = true;
    // 清空表格
        ui->tableWidget_Order->setRowCount(0);
        double total = 0.0;

        // 遍历当前订单菜品，添加到表格
        for (size_t i = 0; i < currentOrderDishes.size(); ++i) {
            const auto& dish = currentOrderDishes[i];
            int row = ui->tableWidget_Order->rowCount();
            ui->tableWidget_Order->insertRow(row);

            // 菜品名称（第0列）
            QTableWidgetItem* nameItem = new QTableWidgetItem(dish.getName());
            nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);  // 不可编辑
            ui->tableWidget_Order->setItem(row, 0, nameItem);

            // 数量（第1列，默认1，允许双击修改）
            QTableWidgetItem* countItem = new QTableWidgetItem("1");
            countItem->setTextAlignment(Qt::AlignCenter);  // 居中显示
            ui->tableWidget_Order->setItem(row, 1, countItem);

            // 单价（第2列）
            QTableWidgetItem* priceItem = new QTableWidgetItem(QString::number(dish.getPrice(), 'f', 1));
            priceItem->setFlags(priceItem->flags() & ~Qt::ItemIsEditable);  // 不可编辑
            priceItem->setTextAlignment(Qt::AlignCenter);
            ui->tableWidget_Order->setItem(row, 2, priceItem);

            // 小计（第3列：单价 × 数量）
            double subtotal = dish.getPrice() * 1;  // 默认数量1
            QTableWidgetItem* subtotalItem = new QTableWidgetItem(QString::number(subtotal, 'f', 1));
            subtotalItem->setFlags(subtotalItem->flags() & ~Qt::ItemIsEditable);  // 不可编辑
            subtotalItem->setTextAlignment(Qt::AlignCenter);
            ui->tableWidget_Order->setItem(row, 3, subtotalItem);

            total += subtotal;  // 累加总价
        }

        // 更新总价标签（保留1位小数）
        ui->label_Total->setText(QString("总价：%1 元").arg(total, 0, 'f', 1));
    updatingTable = false;
}


void MainWindow::onTableItemDoubleClicked(QTableWidgetItem* item)
{
    // 只允许修改第1列（数量列）
    if (item->column() != 1) return;

    // 开启单元格编辑
    ui->tableWidget_Order->editItem(item);
}

void MainWindow::onOrderItemChanged(QTableWidgetItem* item)
{
    if (updatingTable) return;
    if (!item || item->column() != 1) return;

    int row = item->row();
    bool ok = false;
    int count = item->text().toInt(&ok);
    if (!ok || count <= 0) {
        updatingTable = true;
        item->setText("1");
        updatingTable = false;
        QMessageBox::warning(this, "警告", "数量必须是正整数！");
        count = 1;
    }

    double price = ui->tableWidget_Order->item(row, 2)->text().toDouble();
    double subtotal = price * count;
    updatingTable = true;
    ui->tableWidget_Order->item(row, 3)->setText(QString::number(subtotal, 'f', 1));
    updatingTable = false;

    double total = 0.0;
    for (int i = 0; i < ui->tableWidget_Order->rowCount(); ++i) {
        total += ui->tableWidget_Order->item(i, 3)->text().toDouble();
    }
    ui->label_Total->setText(QString("总价：%1 元").arg(total, 0, 'f', 1));
}


// === 槽函数：添加选中菜品到订单 ===
void MainWindow::onAddDishClicked()
{
    // 获取左侧列表选中的菜品项
    QListWidgetItem* selectedItem = ui->listWidget_Menu->currentItem();
    if (!selectedItem) {
        QMessageBox::warning(this, "提示", "请先在左侧菜单选择菜品！");
        return;
    }

    // 解析菜品名称和价格（格式："鱼香肉丝（25.0 元）"）
    QString itemText = selectedItem->text();
    QString dishName = itemText.split("（").first();
    double price = itemText.split("（").last().remove(" 元）").toDouble();

    // 添加到当前订单菜品列表
    currentOrderDishes.push_back(Dish(dishName, price));

    // 更新表格显示
    updateOrderTable();
}


// === 槽函数：删除选中菜品 ===
void MainWindow::onRemoveDishClicked()
{
    // 获取表格选中的行
    int selectedRow = ui->tableWidget_Order->currentRow();
    if (selectedRow == -1) {
        QMessageBox::warning(this, "提示", "请先在订单表格中选择要删除的菜品！");
        return;
    }

    // 从当前订单列表中删除对应菜品
    currentOrderDishes.erase(currentOrderDishes.begin() + selectedRow);

    // 更新表格显示
    updateOrderTable();
}


void MainWindow::onSubmitOrderClicked()
{
    if (currentOrderDishes.empty()) {
        QMessageBox::warning(this, "提示", "订单为空，无法提交！");
        return;
    }

    // 提交前预览价格表并确认
    QString preview = buildCurrentOrderPreview();
    auto ret = QMessageBox::question(this, "提交确认", preview + "\n是否确认提交？",
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (ret != QMessageBox::Yes) return;

    // 从表格读取数量，构建订单项
    std::vector<OrderItem> orderItems;
    for (int row = 0; row < ui->tableWidget_Order->rowCount(); ++row) {
        QString name = ui->tableWidget_Order->item(row, 0)->text();
        int quantity = ui->tableWidget_Order->item(row, 1)->text().toInt();
        double price = ui->tableWidget_Order->item(row, 2)->text().toDouble();
        orderItems.emplace_back(Dish(name, price), quantity);
    }

    // 创建订单对象（堂食/外卖）
    std::unique_ptr<Order> newOrder;
    if (ui->radioButton_DineIn->isChecked()) {
        newOrder = std::make_unique<DineInOrder>(orderItems);
    } else {
        currentDistance = ui->doubleSpinBox_Distance->value();
        newOrder = std::make_unique<TakeOutOrder>(orderItems, currentDistance);
    }

    // 调用业务逻辑：添加订单到管理器
    orderManager.addOrder(std::move(newOrder));

    // 重置当前订单和UI
    currentOrderDishes.clear();
    updateOrderTable();  // 清空表格
    QMessageBox::information(this, "成功", "订单提交成功！");
    statusBar()->showMessage(QString("订单已提交，当前总收入：%1 元")
                             .arg(orderManager.getTotalRevenue(), 0, 'f', 1));
}
QString MainWindow::buildCurrentOrderPreview() const
{
    QStringList lines;
    lines << "【当前订单价格表】";
    QDateTime now = QDateTime::currentDateTime();
    lines << QString("时间：%1").arg(now.toString("yyyy-MM-dd HH:mm:ss"));
    lines << QString("点菜方式：%1").arg(ui->radioButton_DineIn->isChecked() ? "堂食" : "外卖");
    lines << "明细：";

    double rawSubtotal = 0.0;
    for (int row = 0; row < ui->tableWidget_Order->rowCount(); ++row) {
        QString name = ui->tableWidget_Order->item(row, 0)->text();
        int quantity = ui->tableWidget_Order->item(row, 1)->text().toInt();
        double price = ui->tableWidget_Order->item(row, 2)->text().toDouble();
        double sub = price * quantity;
        rawSubtotal += sub;
        lines << QString("- %1 x%2：%3 元/份，小计 %4 元")
                     .arg(name)
                     .arg(quantity)
                     .arg(price, 0, 'f', 1)
                     .arg(sub, 0, 'f', 1);
    }

    if (ui->radioButton_DineIn->isChecked()) {
        bool hasDiscount = rawSubtotal >= 100.0;
        double discountAmount = hasDiscount ? rawSubtotal * 0.1 : 0.0;
        double finalPay = hasDiscount ? rawSubtotal * 0.9 : rawSubtotal;
        lines << QString("原价：%1 元").arg(rawSubtotal, 0, 'f', 1);
        lines << QString("折扣：%1")
                     .arg(hasDiscount ? QString("9折（优惠 %1 元)").arg(discountAmount, 0, 'f', 1)
                                      : "无");
        lines << QString("实付：%1 元").arg(finalPay, 0, 'f', 1);
    } else {
        double distance = ui->doubleSpinBox_Distance->value();
        double fee = distance < 3.0 ? 7.0 : (distance <= 5.0 ? 10.0 : 15.0);
        double finalPay = rawSubtotal + fee;
        lines << QString("菜品总价：%1 元").arg(rawSubtotal, 0, 'f', 1);
        lines << "折扣：无";
        lines << QString("配送距离：%1 公里，运费：%2 元").arg(distance, 0, 'f', 1).arg(fee, 0, 'f', 1);
        lines << QString("实付：%1 元").arg(finalPay, 0, 'f', 1);
    }

    return lines.join("\n");
}

void MainWindow::onViewTodayTriggered()
{
    QString summary = QString::fromStdString(orderManager.getTodaySummaryCombined());
    if (summary.trimmed().isEmpty()) {
        QMessageBox::information(this, "今日订单", "今日暂无订单。");
        return;
    }
    QMessageBox::information(this, "今日订单", summary);
}

void MainWindow::onViewHistoryTriggered()
{
    // 先询问：直接查看汇总，还是按单号查询
    QStringList options; options << "查看全部汇总" << "按单号查询";
    bool ok = false;
    QString choice = QInputDialog::getItem(this, "历史订单", "选择操作：", options, 0, false, &ok);
    if (!ok) return;

    if (choice == "按单号查询") {
        QString orderId = QInputDialog::getText(this, "按单号查询", "输入订单号：");
        if (orderId.trimmed().isEmpty()) return;
        std::string details = orderManager.getDetailsById(orderId.trimmed());
        if (details.empty()) {
            QMessageBox::warning(this, "查询结果", "未找到该订单号。");
        } else {
            QMessageBox::information(this, "查询结果", QString::fromStdString(details));
        }
        return;
    }

    QString summary = QString::fromStdString(orderManager.getHistorySummaryCombined());
    if (summary.trimmed().isEmpty()) {
        QMessageBox::information(this, "历史订单", "暂无历史订单。");
        return;
    }
    QMessageBox::information(this, "历史订单", summary);
}

void MainWindow::onViewTodayDineIn()
{
    QString s = QString::fromStdString(orderManager.getTodayDineInSummary());
    if (s.trimmed().isEmpty()) {
        QMessageBox::information(this, "今日堂食", "今日暂无堂食订单。");
        return;
    }
    QMessageBox::information(this, "今日堂食", s);
}

void MainWindow::onViewTodayTakeOut()
{
    QString s = QString::fromStdString(orderManager.getTodayTakeOutSummary());
    if (s.trimmed().isEmpty()) {
        QMessageBox::information(this, "今日外卖", "今日暂无外卖订单。");
        return;
    }
    QMessageBox::information(this, "今日外卖", s);
}

void MainWindow::onNewFileTriggered()
{
    // 清空当前订单表与暂存的菜品
    currentOrderDishes.clear();
    updateOrderTable();
    // 重置选择
    ui->radioButton_DineIn->setChecked(true);
    ui->doubleSpinBox_Distance->setValue(3.0);
    statusBar()->showMessage("已新建空订单");
}

void MainWindow::onExitTriggered()
{
    // 询问是否退出
    auto ret = QMessageBox::question(this, "退出", "确定要退出程序吗？",
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        qApp->quit();
    }
}


