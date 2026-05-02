#include "main_window.h"
#include "plot_widget.h"
#include "regression.h"
#include "csv_io.h"

#include <QTableWidget>
#include <QTableWidgetItem>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QStringList>
#include <QSignalBlocker>
#include <algorithm>
#include <cmath>

namespace {

// Парсит число из ячейки таблицы. Принимает и точку, и запятую.
bool parseTableNumber(QString text, double &value)
{
    text = text.trimmed();
    text.replace(',', '.');

    bool ok = false;
    value = text.toDouble(&ok);
    return ok && std::isfinite(value);
}

// Собирает точки из таблицы. Номера битых строк пишет в badRows (нумерация с 1).
QVector<QPointF> collectPointsFromTable(QTableWidget *table,
                                        QVector<int> *badRows = nullptr)
{
    QVector<QPointF> pts;
    if (badRows)
        badRows->clear();

    for (int r = 0; r < table->rowCount(); ++r) {
        QTableWidgetItem *itx = table->item(r, 0);
        QTableWidgetItem *ity = table->item(r, 1);

        const QString sx = itx ? itx->text().trimmed() : QString();
        const QString sy = ity ? ity->text().trimmed() : QString();

        // Пустую строку пропускаем — это просто запасная строка таблицы.
        if (sx.isEmpty() && sy.isEmpty())
            continue;

        double x = 0.0, y = 0.0;
        const bool okx = !sx.isEmpty() && parseTableNumber(sx, x);
        const bool oky = !sy.isEmpty() && parseTableNumber(sy, y);

        if (okx && oky) {
            pts.append(QPointF(x, y));
        } else if (badRows) {
            // В таблице строки нумеруются с 1, поэтому r + 1.
            badRows->append(r + 1);
        }
    }
    return pts;
}

// Список номеров строк через запятую. Хвост длинных списков обрезается.
QString shortRowList(const QVector<int> &rows)
{
    QStringList result;
    const int limit = std::min(static_cast<int>(rows.size()), 5);
    for (int i = 0; i < limit; ++i)
        result << QString::number(rows[i]);

    if (rows.size() > limit)
        result << QStringLiteral("...");

    return result.join(QStringLiteral(", "));
}

// Заполняет таблицу значениями из массива точек. Минимум 5 строк остаётся под ввод.
void populateTable(QTableWidget *table, const QVector<QPointF> &pts)
{
    const QSignalBlocker blocker(table);
    table->clearContents();
    table->setRowCount(std::max(5, static_cast<int>(pts.size())));
    for (int i = 0; i < pts.size(); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(pts[i].x())));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(pts[i].y())));
    }
}

// Строит текст уравнения с правильным знаком: "y = a · x + b" или "y = a · x - b".
QString formatEquation(double a, double b)
{
    const QString sign = (b >= 0) ? "+" : "-";
    return QString("Уравнение:  y = %1 · x %2 %3")
        .arg(a,           0, 'f', 4)
        .arg(sign)
        .arg(std::abs(b), 0, 'f', 4);
}

// Записывает результат регрессии в три метки.
void updateResultLabels(const RegressionResult &r,
                        QLabel *equation, QLabel *r2, QLabel *corr)
{
    equation->setText(formatEquation(r.a, r.b));
    r2  ->setText(QString("R² = %1").arg(r.r2, 0, 'f', 4));
    corr->setText(QString("Корреляция r = %1").arg(r.r, 0, 'f', 4));
}

// Возвращает все четыре метки в пустое состояние с прочерком.
void resetResultLabels(QLabel *equation, QLabel *r2, QLabel *corr, QLabel *pred)
{
    equation->setText(QStringLiteral("Уравнение: —"));
    r2      ->setText(QStringLiteral("R² = —"));
    corr    ->setText(QStringLiteral("Корреляция r = —"));
    pred    ->setText(QStringLiteral("Y = —"));
}

// Печатает сообщение в строке статуса. Ошибки выделяются красным.
void showStatus(QLabel *status, const QString &text, bool isError = false)
{
    status->setText(text);
    status->setStyleSheet(
        isError ? "color: #b22; padding: 4px; font-weight: bold;"
                : "color: #333; padding: 4px;");
}

// Пишет в таблицу демо данные, чтобы при первом запуске было что считать.
void fillDemoData(QTableWidget *table)
{
    const QSignalBlocker blocker(table);
    const double xs[] = { 1, 2, 3, 4, 5 };
    const double ys[] = { 2.1, 3.9, 6.2, 7.8, 10.1 };
    for (int i = 0; i < 5; ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(xs[i])));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(ys[i])));
    }
}

}


// Конструктор: создаёт и расставляет элементы интерфейса, подключает сигналы.
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_table(nullptr), m_plot(nullptr),
      m_predictInput(nullptr),
      m_equationLabel(nullptr), m_r2Label(nullptr), m_corrLabel(nullptr),
      m_predictResultLabel(nullptr), m_statusLabel(nullptr),
      m_addRowBtn(nullptr), m_removeRowBtn(nullptr), m_clearBtn(nullptr),
      m_loadBtn(nullptr), m_saveBtn(nullptr),
      m_calcBtn(nullptr), m_predictBtn(nullptr),
      m_lastResult({0, 0, 0, 0, 0, false})
{
    setWindowTitle(QStringLiteral(
        "Линейная регрессия — курсовой проект"));
    resize(1100, 650);

    // Таблица ввода точек.
    m_table = new QTableWidget(5, 2, this);
    m_table->setHorizontalHeaderLabels(QStringList() << "X" << "Y");
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setDefaultSectionSize(24);

    // Кнопки управления.
    m_addRowBtn    = new QPushButton(QStringLiteral("Добавить строку"));
    m_removeRowBtn = new QPushButton(QStringLiteral("Удалить строку"));
    m_clearBtn     = new QPushButton(QStringLiteral("Очистить"));
    m_loadBtn      = new QPushButton(QStringLiteral("Загрузить CSV…"));
    m_saveBtn      = new QPushButton(QStringLiteral("Сохранить CSV…"));
    m_calcBtn      = new QPushButton(QStringLiteral("Рассчитать регрессию"));
    m_predictBtn   = new QPushButton(QStringLiteral("Предсказать Y"));

    // Метки с результатом и статусом.
    m_equationLabel      = new QLabel(QStringLiteral("Уравнение: —"));
    m_r2Label            = new QLabel(QStringLiteral("R² = —"));
    m_corrLabel          = new QLabel(QStringLiteral("Корреляция r = —"));
    m_predictResultLabel = new QLabel(QStringLiteral("Y = —"));
    m_statusLabel        = new QLabel(QStringLiteral("Готово к работе."));
    m_statusLabel->setStyleSheet("color: #333; padding: 4px;");

    // Поле ввода X для предсказания.
    m_predictInput = new QDoubleSpinBox;
    m_predictInput->setRange(-1e9, 1e9);
    m_predictInput->setDecimals(4);
    m_predictInput->setSingleStep(1.0);

    m_plot = new PlotWidget(this);

    // Левая колонка: исходные данные.
    QGroupBox *inputGroup = new QGroupBox(QStringLiteral("Исходные данные"));
    QVBoxLayout *inputLayout = new QVBoxLayout(inputGroup);
    inputLayout->addWidget(m_table);

    QHBoxLayout *rowBtnLayout = new QHBoxLayout;
    rowBtnLayout->addWidget(m_addRowBtn);
    rowBtnLayout->addWidget(m_removeRowBtn);
    rowBtnLayout->addWidget(m_clearBtn);
    inputLayout->addLayout(rowBtnLayout);

    QHBoxLayout *fileBtnLayout = new QHBoxLayout;
    fileBtnLayout->addWidget(m_loadBtn);
    fileBtnLayout->addWidget(m_saveBtn);
    inputLayout->addLayout(fileBtnLayout);

    // Левая колонка: результат.
    QGroupBox *resultGroup = new QGroupBox(QStringLiteral("Результат аппроксимации"));
    QVBoxLayout *resultLayout = new QVBoxLayout(resultGroup);
    resultLayout->addWidget(m_calcBtn);
    resultLayout->addWidget(m_equationLabel);
    resultLayout->addWidget(m_r2Label);
    resultLayout->addWidget(m_corrLabel);

    // Левая колонка: предсказание.
    QGroupBox *predictGroup = new QGroupBox(QStringLiteral("Предсказание"));
    QGridLayout *predictLayout = new QGridLayout(predictGroup);
    predictLayout->addWidget(new QLabel("X:"),     0, 0);
    predictLayout->addWidget(m_predictInput,       0, 1);
    predictLayout->addWidget(m_predictBtn,         0, 2);
    predictLayout->addWidget(m_predictResultLabel, 1, 0, 1, 3);

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(inputGroup);
    leftLayout->addWidget(resultGroup);
    leftLayout->addWidget(predictGroup);
    leftLayout->addStretch();

    // Правая колонка: график и статус.
    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->addWidget(m_plot, /*stretch=*/1);
    rightLayout->addWidget(m_statusLabel);

    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->addLayout(leftLayout,  0);
    mainLayout->addLayout(rightLayout, 1);

    QWidget *central = new QWidget(this);
    central->setLayout(mainLayout);
    setCentralWidget(central);

    // Привязка кнопок и таблицы к слотам.
    connect(m_addRowBtn,    &QPushButton::clicked, this, &MainWindow::onAddRow);
    connect(m_removeRowBtn, &QPushButton::clicked, this, &MainWindow::onRemoveRow);
    connect(m_clearBtn,     &QPushButton::clicked, this, &MainWindow::onClearAll);
    connect(m_loadBtn,      &QPushButton::clicked, this, &MainWindow::onLoadCsv);
    connect(m_saveBtn,      &QPushButton::clicked, this, &MainWindow::onSaveCsv);
    connect(m_calcBtn,      &QPushButton::clicked, this, &MainWindow::onCalculate);
    connect(m_predictBtn,   &QPushButton::clicked, this, &MainWindow::onPredict);
    connect(m_table, &QTableWidget::itemChanged,
            this, &MainWindow::onTableDataChanged);

    fillDemoData(m_table);
}


// Сбрасывает результат регрессии и обновляет интерфейс. Вызывается при изменении данных.
void MainWindow::invalidateRegression(const QString &statusText)
{
    m_lastResult = { 0, 0, 0, 0, 0, false };

    const QVector<QPointF> pts = collectPointsFromTable(m_table);
    m_plot->setData(pts);
    m_plot->setRegressionLine(0, 0, false);
    m_plot->setPredictionPoint(QPointF(), false);

    resetResultLabels(m_equationLabel, m_r2Label, m_corrLabel,
                      m_predictResultLabel);

    if (!statusText.isEmpty())
        showStatus(m_statusLabel, statusText);
}

// Добавляет новую строку в конец таблицы.
void MainWindow::onAddRow()
{
    m_table->insertRow(m_table->rowCount());
}

// Удаляет выбранную строку, либо последнюю, если ничего не выбрано.
void MainWindow::onRemoveRow()
{
    const int oldRowCount = m_table->rowCount();
    const int row = m_table->currentRow();
    if (row >= 0)
        m_table->removeRow(row);
    else if (m_table->rowCount() > 0)
        m_table->removeRow(m_table->rowCount() - 1);

    if (m_table->rowCount() != oldRowCount)
        invalidateRegression(QStringLiteral("Данные изменены. Нажмите «Рассчитать регрессию» заново."));
}

// Полная очистка таблицы и результатов.
void MainWindow::onClearAll()
{
    const QSignalBlocker blocker(m_table);
    m_table->clearContents();
    m_table->setRowCount(5);
    m_lastResult = { 0, 0, 0, 0, 0, false };
    m_plot->clearAll();
    resetResultLabels(m_equationLabel, m_r2Label, m_corrLabel,
                      m_predictResultLabel);
    showStatus(m_statusLabel, QStringLiteral("Данные очищены."));
}

// Загрузка точек из CSV-файла через диалог открытия.
void MainWindow::onLoadCsv()
{
    const QString file = QFileDialog::getOpenFileName(
        this, QStringLiteral("Открыть CSV-файл"),
        QString(),
        QStringLiteral("CSV (*.csv);;Текстовые файлы (*.txt);;Все файлы (*)"));
    if (file.isEmpty())
        return;

    QVector<QPointF> pts;
    QString err;
    if (!loadPointsFromCsv(file, pts, err)) {
        showStatus(m_statusLabel, err, true);
        return;
    }

    // Перенесли точки в таблицу и сбросили старый результат.
    populateTable(m_table, pts);
    m_lastResult = { 0, 0, 0, 0, 0, false };
    m_plot->setData(pts);
    m_plot->setRegressionLine(0, 0, false);
    m_plot->setPredictionPoint(QPointF(), false);
    resetResultLabels(m_equationLabel, m_r2Label, m_corrLabel,
                      m_predictResultLabel);
    showStatus(m_statusLabel,
               QStringLiteral("Загружено точек: %1. Нажмите «Рассчитать регрессию».").arg(pts.size()));
}

// Сохранение текущих точек в CSV-файл через диалог сохранения.
void MainWindow::onSaveCsv()
{
    QVector<int> badRows;
    const QVector<QPointF> pts = collectPointsFromTable(m_table, &badRows);

    // Если в таблице есть битые строки — сохранять не даём.
    if (!badRows.isEmpty()) {
        showStatus(m_statusLabel,
                   QStringLiteral("Некорректные данные в строках таблицы: %1. "
                                  "Заполните X и Y числовыми значениями или очистите строку полностью.")
                       .arg(shortRowList(badRows)),
                   true);
        return;
    }

    if (pts.isEmpty()) {
        showStatus(m_statusLabel,
                   QStringLiteral("Нет данных для сохранения."), true);
        return;
    }

    const QString file = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить CSV-файл"),
        "data.csv", QStringLiteral("CSV (*.csv)"));
    if (file.isEmpty())
        return;

    QString err;
    if (!savePointsToCsv(file, pts, err)) {
        showStatus(m_statusLabel, err, true);
        return;
    }
    showStatus(m_statusLabel, QStringLiteral("Сохранено в %1").arg(file));
}

// Считает регрессию по точкам из таблицы и обновляет график и метки.
void MainWindow::onCalculate()
{
    QVector<int> badRows;
    const QVector<QPointF> pts = collectPointsFromTable(m_table, &badRows);
    if (!badRows.isEmpty()) {
        showStatus(m_statusLabel,
                   QStringLiteral("Некорректные данные в строках таблицы: %1. "
                                  "Заполните X и Y числовыми значениями или очистите строку полностью.")
                       .arg(shortRowList(badRows)),
                   true);
        return;
    }

    if (pts.size() < 2) {
        showStatus(m_statusLabel,
                   QStringLiteral("Нужно минимум 2 точки для регрессии."), true);
        return;
    }

    m_lastResult = fitLinearRegression(pts);
    if (!m_lastResult.ok) {
        // Расчёт не удался из-за совпадения всех X.
        showStatus(m_statusLabel,
                   QStringLiteral("Не удалось построить регрессию: все X одинаковы."),
                   true);
        m_plot->setData(pts);
        m_plot->setRegressionLine(0, 0, false);
        return;
    }

    // Рисуем точки и прямую, очищаем старое предсказание.
    m_plot->setData(pts);
    m_plot->setRegressionLine(m_lastResult.a, m_lastResult.b, true);
    m_plot->setPredictionPoint(QPointF(), false);

    updateResultLabels(m_lastResult,
                       m_equationLabel, m_r2Label, m_corrLabel);
    showStatus(m_statusLabel,
               QStringLiteral("Регрессия построена по %1 точкам.").arg(pts.size()));
}

// Считает Y по введённому X, выводит результат текстом и точкой на графике.
void MainWindow::onPredict()
{
    if (!m_lastResult.ok) {
        showStatus(m_statusLabel,
                   QStringLiteral("Сначала нажмите «Рассчитать регрессию»."),
                   true);
        return;
    }

    const double x = m_predictInput->value();
    const double y = predictY(m_lastResult, x);

    m_predictResultLabel->setText(
        QString("Y(%1) = %2").arg(x, 0, 'f', 4).arg(y, 0, 'f', 4));
    m_plot->setPredictionPoint(QPointF(x, y), true);
    showStatus(m_statusLabel,
               QString("Предсказание: при x=%1 получено y=%2")
                   .arg(x, 0, 'f', 4).arg(y, 0, 'f', 4));
}

// Реакция на правку любой ячейки таблицы.
void MainWindow::onTableDataChanged()
{
    invalidateRegression(QStringLiteral("Данные изменены. Нажмите «Рассчитать регрессию» заново."));
}
