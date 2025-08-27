#ifndef DISH_H
#define DISH_H
#include <QString>

class Dish
{
public:
    Dish(const QString& name,double price,const QString& imagePath = QString(), const QString& id = QString());
    QString getName() const;
    double getPrice() const;
    QString getImagePath() const;
    QString getId() const;
private:
    QString m_id;
    QString m_name;
    double m_price;
    QString m_imagePath;
};

#endif // DISH_H
