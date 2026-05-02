#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

// Главное окно приложения.

#include <QMainWindow>
#include <QString>
#include "regression.h"

class QTableWidget;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class PlotWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAddRow();
    void onRemoveRow();
    void onClearAll();
    void onLoadCsv();
    void onSaveCsv();
    void onCalculate();
    void onPredict();
    void onTableDataChanged();

private:
    // Сбрасывает прямую и метки. Вызывается, когда данные изменились.
    void invalidateRegression(const QString &statusText = QString());

    QTableWidget   *m_table;
    PlotWidget     *m_plot;
    QDoubleSpinBox *m_predictInput;
    QLabel         *m_equationLabel;
    QLabel         *m_r2Label;
    QLabel         *m_corrLabel;
    QLabel         *m_predictResultLabel;
    QLabel         *m_statusLabel;

    QPushButton    *m_addRowBtn;
    QPushButton    *m_removeRowBtn;
    QPushButton    *m_clearBtn;
    QPushButton    *m_loadBtn;
    QPushButton    *m_saveBtn;
    QPushButton    *m_calcBtn;
    QPushButton    *m_predictBtn;

    // Последний успешный результат — нужен для предсказания.
    RegressionResult m_lastResult;
};

#endif // MAIN_WINDOW_H
