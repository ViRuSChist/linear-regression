#include "plot_widget.h"
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QPaintEvent>
#include <cmath>
#include <algorithm>

namespace {

// Отступы от краёв виджета до области графика.
const int MARGIN_LEFT   = 60;
const int MARGIN_RIGHT  = 20;
const int MARGIN_TOP    = 20;
const int MARGIN_BOTTOM = 40;

// Геометрия графика: границы данных и размер виджета.
struct PlotFrame
{
    double xMin, xMax, yMin, yMax;
    int    width, height;
};

// Переводит точку из координат данных в пиксели виджета. Ось Y инвертируется.
QPointF dataToScreen(const PlotFrame &fr, const QPointF &p)
{
    const int w = fr.width  - MARGIN_LEFT - MARGIN_RIGHT;
    const int h = fr.height - MARGIN_TOP  - MARGIN_BOTTOM;

    const double tx = (p.x() - fr.xMin) / (fr.xMax - fr.xMin);
    const double ty = (p.y() - fr.yMin) / (fr.yMax - fr.yMin);

    return QPointF(MARGIN_LEFT + tx * w,
                   MARGIN_TOP  + (1.0 - ty) * h);
}

// Подбирает шаг сетки, кратный 1, 2 или 5 на степень десятки.
double niceStep(double range, int targetTicks)
{
    if (range <= 0.0 || targetTicks <= 0) return 1.0;
    const double raw  = range / targetTicks;
    const double mag  = std::pow(10.0, std::floor(std::log10(raw)));
    const double norm = raw / mag;
    double nice;
    if      (norm < 1.5) nice = 1.0;
    else if (norm < 3.0) nice = 2.0;
    else if (norm < 7.0) nice = 5.0;
    else                 nice = 10.0;
    return nice * mag;
}

// Прямоугольник самой области графика (без полей с подписями).
QRectF plotRect(const PlotFrame &fr)
{
    return QRectF(MARGIN_LEFT, MARGIN_TOP,
                  fr.width  - MARGIN_LEFT - MARGIN_RIGHT,
                  fr.height - MARGIN_TOP  - MARGIN_BOTTOM);
}

// Заливка фона графика и рамка вокруг.
void drawBackground(QPainter &p, const PlotFrame &fr)
{
    const QRectF r = plotRect(fr);
    p.fillRect(r, QColor(252, 252, 252));
    p.setPen(QPen(Qt::gray, 1));
    p.drawRect(r);
}

// Сетка и числовые подписи делений по обеим осям.
void drawGrid(QPainter &p, const PlotFrame &fr)
{
    const double stepX = niceStep(fr.xMax - fr.xMin, 8);
    const double stepY = niceStep(fr.yMax - fr.yMin, 6);

    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);

    // Вертикальные линии и подписи по X.
    double xTick = std::ceil(fr.xMin / stepX) * stepX;
    while (xTick <= fr.xMax) {
        const QPointF top = dataToScreen(fr, QPointF(xTick, fr.yMax));
        const QPointF bot = dataToScreen(fr, QPointF(xTick, fr.yMin));

        p.setPen(QPen(QColor(230, 230, 230), 1));
        p.drawLine(top, bot);

        p.setPen(Qt::black);
        p.drawText(QRectF(bot.x() - 30, bot.y() + 2, 60, 18),
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(xTick, 'g', 4));
        xTick += stepX;
    }

    // Горизонтальные линии и подписи по Y.
    double yTick = std::ceil(fr.yMin / stepY) * stepY;
    while (yTick <= fr.yMax) {
        const QPointF l = dataToScreen(fr, QPointF(fr.xMin, yTick));
        const QPointF r = dataToScreen(fr, QPointF(fr.xMax, yTick));

        p.setPen(QPen(QColor(230, 230, 230), 1));
        p.drawLine(l, r);

        p.setPen(Qt::black);
        p.drawText(QRectF(l.x() - MARGIN_LEFT + 2, l.y() - 8,
                          MARGIN_LEFT - 6, 16),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(yTick, 'g', 4));
        yTick += stepY;
    }
}

// Подписи "X" внизу и "Y" слева (Y повёрнут на 90°).
void drawAxisLabels(QPainter &p, int width, int height)
{
    p.setPen(Qt::black);
    p.drawText(QRectF(0, height - 20, width, 18), Qt::AlignHCenter, "X");

    p.save();
    p.translate(12, height / 2);
    p.rotate(-90);
    p.drawText(QRectF(-40, -10, 80, 20), Qt::AlignCenter, "Y");
    p.restore();
}

// Рисует прямую регрессии красным. Линия обрезается по границам области.
void drawRegressionLine(QPainter &p, const PlotFrame &fr, double a, double b)
{
    // Берём две точки на границах диапазона X и соединяем их.
    const QPointF p1(fr.xMin, a * fr.xMin + b);
    const QPointF p2(fr.xMax, a * fr.xMax + b);

    p.setPen(QPen(QColor(220, 50, 50), 2));
    p.setClipRect(plotRect(fr));
    p.drawLine(dataToScreen(fr, p1), dataToScreen(fr, p2));
    p.setClipping(false);
}

// Рисует исходные точки данных синими кружками.
void drawPoints(QPainter &p, const PlotFrame &fr, const QVector<QPointF> &pts)
{
    p.setPen(QPen(QColor(30, 90, 180), 1));
    p.setBrush(QBrush(QColor(70, 130, 220)));
    for (int i = 0; i < pts.size(); ++i)
        p.drawEllipse(dataToScreen(fr, pts[i]), 4.5, 4.5);
}

// Рисует точку предсказания: зелёный кружок с белым крестиком, чтобы её было видно среди исходных.
void drawPredictPoint(QPainter &p, const PlotFrame &fr, const QPointF &pt)
{
    const QPointF s = dataToScreen(fr, pt);
    p.setBrush(QBrush(QColor(30, 150, 70)));
    p.setPen(QPen(QColor(20, 100, 40), 2));
    p.drawEllipse(s, 6, 6);

    p.setPen(QPen(Qt::white, 2));
    p.drawLine(s + QPointF(-3, 0), s + QPointF(3, 0));
    p.drawLine(s + QPointF(0, -3), s + QPointF(0, 3));
}

}


// Конструктор: задаёт минимальный размер и белый фон.
PlotWidget::PlotWidget(QWidget *parent)
    : QWidget(parent),
      m_a(0.0), m_b(0.0), m_lineVisible(false),
      m_predictVisible(false),
      m_xMin(0.0), m_xMax(1.0), m_yMin(0.0), m_yMax(1.0)
{
    setMinimumSize(450, 350);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
}

// Полный сброс: убирает точки, прямую и точку предсказания.
void PlotWidget::clearAll()
{
    m_points.clear();
    m_lineVisible    = false;
    m_predictVisible = false;
    recalculateBounds();
    update();
}

// Пересчитывает min/max по X и Y под текущие данные.
void PlotWidget::recalculateBounds()
{
    bool hasBounds = false;
    auto includePoint = [&](const QPointF &pt) {
        if (!hasBounds) {
            m_xMin = m_xMax = pt.x();
            m_yMin = m_yMax = pt.y();
            hasBounds = true;
        } else {
            m_xMin = std::min(m_xMin, pt.x());
            m_xMax = std::max(m_xMax, pt.x());
            m_yMin = std::min(m_yMin, pt.y());
            m_yMax = std::max(m_yMax, pt.y());
        }
    };

    for (int i = 0; i < m_points.size(); ++i)
        includePoint(m_points[i]);

    if (m_predictVisible)
        includePoint(m_predictPoint);

    if (!hasBounds) {
        // Совсем нет данных — ставим стандартный диапазон 0..1.
        m_xMin = 0.0; m_xMax = 1.0;
        m_yMin = 0.0; m_yMax = 1.0;
        return;
    }

    // Все x совпали — расширяем диапазон, иначе будет деление на ноль.
    if (std::abs(m_xMax - m_xMin) < 1e-9) {
        m_xMin -= 1.0;
        m_xMax += 1.0;
    }

    // Учитываем концы прямой в Y-диапазоне, чтобы её не обрезало по вертикали.
    if (m_lineVisible) {
        includePoint(QPointF(m_xMin, m_a * m_xMin + m_b));
        includePoint(QPointF(m_xMax, m_a * m_xMax + m_b));
    }

    // Все y совпали — расширяем диапазон, иначе будет деление на ноль по Y.
    if (std::abs(m_yMax - m_yMin) < 1e-9) {
        m_yMin -= 1.0;
        m_yMax += 1.0;
    }

    // Добавляем 5% запаса по краям, чтобы точки не лепились к рамке.
    const double dx = (m_xMax - m_xMin) * 0.05;
    const double dy = (m_yMax - m_yMin) * 0.05;
    m_xMin -= dx; m_xMax += dx;
    m_yMin -= dy; m_yMax += dy;
}

// Задаёт новые точки и перерисовывает виджет.
void PlotWidget::setData(const QVector<QPointF> &points)
{
    m_points = points;
    recalculateBounds();
    update();
}

// Задаёт коэффициенты прямой регрессии и её видимость.
void PlotWidget::setRegressionLine(double a, double b, bool visible)
{
    m_a = a;
    m_b = b;
    m_lineVisible = visible;
    recalculateBounds();
    update();
}

// Задаёт точку предсказания и её видимость.
void PlotWidget::setPredictionPoint(const QPointF &p, bool visible)
{
    m_predictPoint = p;
    m_predictVisible = visible;
    recalculateBounds();
    update();
}

// Главный метод отрисовки. Qt вызывает его сам при каждой перерисовке.
void PlotWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const PlotFrame fr = { m_xMin, m_xMax, m_yMin, m_yMax,
                           width(), height() };

    drawBackground(p, fr);

    // Если рисовать нечего — показываем подсказку и выходим.
    if (m_points.isEmpty() && !m_lineVisible && !m_predictVisible) {
        p.setPen(Qt::darkGray);
        p.drawText(plotRect(fr), Qt::AlignCenter,
                   QStringLiteral("Введите данные и нажмите «Рассчитать»"));
        return;
    }

    drawGrid(p, fr);
    drawAxisLabels(p, width(), height());

    if (m_lineVisible)
        drawRegressionLine(p, fr, m_a, m_b);

    drawPoints(p, fr, m_points);

    if (m_predictVisible)
        drawPredictPoint(p, fr, m_predictPoint);
}
