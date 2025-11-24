#include "histogramview.h"

#include <QBarCategoryAxis>
#include <QChart>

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
