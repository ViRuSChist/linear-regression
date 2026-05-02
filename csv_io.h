#ifndef CSV_IO_H
#define CSV_IO_H

// Чтение и запись точек (X, Y) в CSV.

#include <QVector>
#include <QPointF>
#include <QString>

// Читает точки из файла. Разделители полей: ';', ',', пробел или таб.
// Десятичный разделитель — точка или запятая. Заголовок (первая нечисловая строка) пропускается.
bool loadPointsFromCsv(const QString &path,
                       QVector<QPointF> &outPoints,
                       QString &errorMsg);

// Записывает точки в формате "X;Y" с десятичной запятой.
bool savePointsToCsv(const QString &path,
                     const QVector<QPointF> &points,
                     QString &errorMsg);

#endif // CSV_IO_H
