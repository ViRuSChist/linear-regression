#include "regression.h"
#include <cmath>

// Метод наименьших квадратов: находит a и b для прямой y = a*x + b.
RegressionResult fitLinearRegression(const QVector<QPointF> &points)
{
    RegressionResult res = { 0.0, 0.0, 0.0, 0.0, 0, false };

    if (points.size() < 2)
        return res;

    const int n = points.size();

    // Считаем суммы для МНК.
    double Sx = 0.0, Sy = 0.0, Sxx = 0.0, Syy = 0.0, Sxy = 0.0;
    for (int i = 0; i < n; ++i) {
        const double x = points[i].x();
        const double y = points[i].y();
        Sx  += x;
        Sy  += y;
        Sxx += x * x;
        Syy += y * y;
        Sxy += x * y;
    }

    // Если все x совпадают, denom = 0 и прямую построить нельзя.
    const double denom = n * Sxx - Sx * Sx;
    if (std::abs(denom) < 1e-12)
        return res;

    // Формулы МНК: a = (n*Sxy - Sx*Sy) / (n*Sxx - Sx²), b = (Sy - a*Sx) / n.
    res.a = (n * Sxy - Sx * Sy) / denom;
    res.b = (Sy - res.a * Sx) / n;

    // Корреляция Пирсона. Для прямой R² совпадает с r².
    const double denomY = n * Syy - Sy * Sy;
    if (denomY > 1e-12) {
        res.r  = (n * Sxy - Sx * Sy) / std::sqrt(denom * denomY);
        res.r2 = res.r * res.r;
    } else {
        // Все y одинаковы, разброса нет — берём r = 0, R² = 1.
        res.r  = 0.0;
        res.r2 = 1.0;
    }

    res.n  = n;
    res.ok = true;
    return res;
}

// Подставляет x в найденное уравнение прямой. (предсказание)
double predictY(const RegressionResult &r, double x)
{
    return r.a * x + r.b;
}
