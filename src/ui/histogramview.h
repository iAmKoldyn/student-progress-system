#pragma once

#include <QtCharts/QChartGlobal>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QValueAxis>
#include <QList>
#include <QStringList>
#include <QPair>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

QT_BEGIN_NAMESPACE
class QBarCategoryAxis;
QT_END_NAMESPACE

class HistogramView : public QChartView
{
    Q_OBJECT
public:
    explicit HistogramView(QWidget *parent = nullptr);

    void showAverages(const QString &title, const QStringList &categories, const QList<double> &values);
    void showMultipleSets(const QString &title, const QStringList &categories,
                          const QList<QPair<QString, QList<double>>> &seriesData,
                          double maxRange = 5.0,
                          const QString &axisTitle = QString());
};
