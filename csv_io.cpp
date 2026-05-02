#include "csv_io.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QtGlobal>
#include <cmath>
#include <algorithm>

namespace {

// Превращает строку в число. Запятая работает как точка.
bool parseNumber(QString text, double &value)
{
    text = text.trimmed();
    text.replace(',', '.');

    bool ok = false;
    value = text.toDouble(&ok);
    return ok && std::isfinite(value);
}

// Делит строку на поля. Сначала пробуем разделители (';', таб),
// потом запятую и пробелы.
QStringList splitCsvLine(const QString &line)
{
    const QString trimmed = line.trimmed();

    if (trimmed.contains(';'))
        return trimmed.split(';', Qt::KeepEmptyParts);

    if (trimmed.contains('\t'))
        return trimmed.split(QRegularExpression("\\t+"), Qt::SkipEmptyParts);

    if (trimmed.contains(',')) {
        const QStringList byComma =
            trimmed.split(QRegularExpression("\\s*,\\s*"), Qt::KeepEmptyParts);

        // 2 поля — обычный CSV "1.5,2.7"; больше — это "1,5 2,7", уйдём на пробелы.
        if (byComma.size() == 2)
            return byComma;
    }

    const QStringList bySpace = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (bySpace.size() >= 2)
        return bySpace;

    return QStringList() << trimmed;
}


// Форматирует число для записи в CSV. Десятичная запятая нужна,
// чтобы Excel в RU-локали не превращал "2.1" в дату.
QString formatCsvNumber(double value)
{
    QString s = QString::number(value, 'g', 10);
    s.replace('.', ',');
    return s;
}

// Список номеров строк через запятую. Если строк больше 5, остальные обрезаются.
QString shortLineList(const QVector<int> &lines)
{
    QStringList result;
    const int limit = std::min(static_cast<int>(lines.size()), 5);
    for (int i = 0; i < limit; ++i)
        result << QString::number(lines[i]);

    if (lines.size() > limit)
        result << QStringLiteral("...");

    return result.join(QStringLiteral(", "));
}

}

// Читает точки из CSV-файла. Возвращает true при успехе.
// Если в файле есть некорректные строки, возвращает false и пишет их номера в errorMsg.
bool loadPointsFromCsv(const QString &path,
                       QVector<QPointF> &outPoints,
                       QString &errorMsg)
{
    outPoints.clear();
    errorMsg.clear();

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        errorMsg = QStringLiteral("Не удалось открыть файл для чтения.");
        return false;
    }

    QTextStream in(&f);

    int lineNo = 0;
    bool firstNonEmptyLine = true;
    QVector<int> badLines;

    // Идём по файлу построчно.
    while (!in.atEnd()) {
        ++lineNo;
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        const QStringList parts = splitCsvLine(line);
        if (parts.size() < 2) {
            // Первая непустая строка может быть заголовком — пропускаем её один раз.
            if (firstNonEmptyLine) {
                firstNonEmptyLine = false;
                continue;
            }
            badLines.append(lineNo);
            continue;
        }

        double x = 0.0, y = 0.0;
        const bool okx = parseNumber(parts[0], x);
        const bool oky = parseNumber(parts[1], y);

        if (!okx || !oky) {
            if (firstNonEmptyLine) {
                firstNonEmptyLine = false;
                continue;
            }
            badLines.append(lineNo);
            continue;
        }

        firstNonEmptyLine = false;
        outPoints.append(QPointF(x, y));
    }
    f.close();

    // Битые строки в файле — считаем загрузку неудачной целиком.
    if (!badLines.isEmpty()) {
        outPoints.clear();
        errorMsg = QStringLiteral("В CSV найдены некорректные строки: %1. "
                                  "Исправьте файл и повторите загрузку.")
                       .arg(shortLineList(badLines));
        return false;
    }

    if (outPoints.isEmpty()) {
        errorMsg = QStringLiteral("В файле не найдено корректных числовых пар.");
        return false;
    }
    return true;
}

// Записывает точки в файл. Числа пишутся через ';' с десятичной запятой.
bool savePointsToCsv(const QString &path,
                     const QVector<QPointF> &points,
                     QString &errorMsg)
{
    errorMsg.clear();

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorMsg = QStringLiteral("Не удалось открыть файл для записи.");
        return false;
    }

    QTextStream out(&f);
    out << "X;Y\n";
    for (int i = 0; i < points.size(); ++i) {
        out << formatCsvNumber(points[i].x())
            << ";"
            << formatCsvNumber(points[i].y())
            << "\n";
    }
    f.close();
    return true;
}
