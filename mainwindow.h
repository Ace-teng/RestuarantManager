#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <vector>
#include "ordermanager.h"
#include "dish.h"
#include <QTableWidgetItem>
#include <QInputDialog>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddDishClicked();       // 添加菜品到订单
    void onRemoveDishClicked();    // 从订单删除菜品
    void onSubmitOrderClicked();   // 提交订单
    void onTableItemDoubleClicked(QTableWidgetItem* item);  // 双击修改数量
    void onOrderItemChanged(QTableWidgetItem* item); // 数量改变后更新小计与总价
    void onViewTodayTriggered();   // 查看今日订单汇总
    void onViewHistoryTriggered(); // 查看历史订单汇总
    void onNewFileTriggered();     // 文件-新建
    void onExitTriggered();        // 文件-退出
    void onViewTodayDineIn();      // 今日堂食流水
    void onViewTodayTakeOut();     // 今日外卖流水

private:
    Ui::MainWindow *ui;
    OrderManager orderManager;          // 订单管理器（核心业务逻辑）
    std::vector<Dish> menu;             // 菜品列表（内存数据）
    std::vector<Dish> currentOrderDishes;  // 当前订单的菜品
    double currentDistance;  // 外卖配送距离
    bool updatingTable = false; // 更新表格过程中的保护标志，避免递归触发

    //辅助函数
    void initOrderTable();            // 初始化订单表格
    void loadMenu();                  // 加载菜品到左侧列表
    void connectSignals();            // 绑定信号槽
    void updateOrderTable();          // 更新订单表格和总价
    QString buildCurrentOrderPreview() const; // 构建当前订单价格表预览
    // 菜单读写与管理
    void refreshMenuList();           // 根据内存menu刷新左侧列表
    void saveMenuToFile();            // 保存菜单至menu.csv
    void reloadMenuFromFile();        // 从menu.csv重载菜单
    void onMenuAddDish();             // 菜单：添加菜品
    void onMenuRemoveDish();          // 菜单：删除菜品
    bool dishNameExists(const QString& name) const; // 名称查重
};
#endif // MAINWINDOW_H
