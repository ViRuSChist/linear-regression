#ifndef PLOT_WIDGET_H
#define PLOT_WIDGET_H

// Виджет области графика: точки, прямая регрессии, точка предсказания.

#include <QWidget>
#include <QVector>
#include <QPointF>

class PlotWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PlotWidget(QWidget *parent = nullptr);

    void setData(const QVector<QPointF> &points);
    void setRegressionLine(double a, double b, bool visible);
    void setPredictionPoint(const QPointF &p, bool visible);
    void clearAll();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    // Пересчитывает границы отображаемой области под текущие данные.
    void recalculateBounds();

    QVector<QPointF> m_points;
    double  m_a;
    double  m_b;
    bool    m_lineVisible;
    QPointF m_predictPoint;
    bool    m_predictVisible;

    // Границы отображаемой области в координатах данных.
    double  m_xMin, m_xMax, m_yMin, m_yMax;
};

#endif // PLOT_WIDGET_H
