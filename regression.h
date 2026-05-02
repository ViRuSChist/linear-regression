#ifndef REGRESSION_H
#define REGRESSION_H

// Линейная регрессия по методу наименьших квадратов.

#include <QVector>
#include <QPointF>

// Результат построения регрессии.
struct RegressionResult
{
    double a;   // наклон
    double b;   // свободный член
    double r;   // корреляция Пирсона
    double r2;  // коэффициент детерминации
    int    n;   // число точек
    bool   ok;  // удалось ли построить прямую
};

// Считает коэффициенты прямой y = a*x + b.
// Если точек меньше двух или все x одинаковы, возвращает ok = false.
RegressionResult fitLinearRegression(const QVector<QPointF> &points);

// Подставляет x в уже найденное уравнение прямой.
double predictY(const RegressionResult &r, double x);

#endif // REGRESSION_H
