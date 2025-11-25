#include "histogramview.h"

#include <QBarCategoryAxis>
#include <QChart>
#include <QStackedBarSeries>

HistogramView::HistogramView(QWidget *parent)
    : QChartView(parent)
{
    setRenderHint(QPainter::Antialiasing);
}

void HistogramView::showAverages(const QString &title, const QStringList &categories, const QList<double> &values)
{
    QList<QPair<QString, QList<double>>> data;
    data.append({tr("Средний балл"), values});
    showMultipleSets(title, categories, data, 5.0, tr("Балл"));
}

void HistogramView::showMultipleSets(const QString &title, const QStringList &categories,
                                     const QList<QPair<QString, QList<double>>> &seriesData,
                                     double maxRange,
                                     const QString &axisTitle)
{
    auto *series = new QBarSeries();
    for (const auto &pair : seriesData) {
        auto *set = new QBarSet(pair.first);
        for (double v : pair.second)
            *set << v;
        series->append(set);
    }

    auto *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(title);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    auto *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto *axisY = new QValueAxis();
    axisY->setRange(0.0, maxRange);
    axisY->setTitleText(axisTitle.isEmpty() ? tr("Значение") : axisTitle);
    axisY->setTickCount(6);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    setChart(chart);
}

void HistogramView::showAdvanced(const QString &title,
                                 const QStringList &categories,
                                 const QList<double> &avgGroup,
                                 const QList<double> &avgStream,
                                 const QList<QList<double>> &distPercent,
                                 const QList<double> &passPercentGroup,
                                 const QList<double> &passPercentStream)
{
    auto *chart = new QChart();
    chart->setTitle(title);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    auto *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);

    // Оси
    auto *axisAvg = new QValueAxis();
    axisAvg->setRange(0.0, 5.0);
    axisAvg->setTitleText(tr("Средний балл"));
    axisAvg->setTickCount(6);
    chart->addAxis(axisAvg, Qt::AlignLeft);

    auto *axisPerc = new QValueAxis();
    axisPerc->setRange(0.0, 100.0);
    axisPerc->setTitleText(tr("% распределение / сдали"));
    axisPerc->setTickCount(6);
    chart->addAxis(axisPerc, Qt::AlignRight);

    // Серия средних баллов
    auto *avgSeries = new QBarSeries();
    auto *setGroup = new QBarSet(tr("Средний балл (группа)"));
    for (double v : avgGroup)
        *setGroup << v;
    avgSeries->append(setGroup);
    if (avgStream.size() == avgGroup.size() && !avgStream.isEmpty()) {
        auto *setStream = new QBarSet(tr("Средний балл (поток)"));
        for (double v : avgStream)
            *setStream << v;
        avgSeries->append(setStream);
    }
    chart->addSeries(avgSeries);
    avgSeries->attachAxis(axisX);
    avgSeries->attachAxis(axisAvg);

    // Стеки распределения 2-5
    auto *stack = new QStackedBarSeries();
    const QString labels[4] = {tr("Оценка 2"), tr("Оценка 3"), tr("Оценка 4"), tr("Оценка 5")};
    for (int i = 0; i < 4; ++i) {
        auto *set = new QBarSet(labels[i]);
        if (i < distPercent.size()) {
            for (double v : distPercent[i])
                *set << v;
        }
        stack->append(set);
    }
    chart->addSeries(stack);
    stack->attachAxis(axisX);
    stack->attachAxis(axisPerc);

    // Доля сдавших (>=3)
    auto *passSeries = new QBarSeries();
    auto *setPass = new QBarSet(tr("Сдали (группа)"));
    for (double v : passPercentGroup)
        *setPass << v;
    passSeries->append(setPass);
    if (passPercentStream.size() == passPercentGroup.size() && !passPercentStream.isEmpty()) {
        auto *setPassStream = new QBarSet(tr("Сдали (поток)"));
        for (double v : passPercentStream)
            *setPassStream << v;
        passSeries->append(setPassStream);
    }
    chart->addSeries(passSeries);
    passSeries->attachAxis(axisX);
    passSeries->attachAxis(axisPerc);

    setChart(chart);
}
