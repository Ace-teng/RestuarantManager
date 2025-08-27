#include "dish.h"
#include <QDebug>
#include <QUuid>

Dish::Dish(const QString& name,double price,const QString& imagePath, const QString& id)
    : m_id(id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id)
    , m_name(name)
    , m_price(price)
    , m_imagePath(imagePath)
{
    if(name.isEmpty()){
        qWarning()<<"警告：菜品名称为空！";
        m_name = "未命名菜品";
    }
    if(price < 0){
        qWarning()<<"警告：菜品价格为负数！已自动修正为0";
        m_price = 0;
    }
}

QString Dish::getName() const{
    return m_name;
}

double Dish::getPrice() const{
    return m_price;
}

QString Dish::getImagePath() const{
    return m_imagePath;
}

QString Dish::getId() const{
    return m_id;
}
