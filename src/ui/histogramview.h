#pragma once

#include <QtCharts/QChartGlobal>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QValueAxis>
#include <QtCharts/QStackedBarSeries>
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

    void showAdvanced(const QString &title,
                      const QStringList &categories,
                      const QList<double> &avgGroup,
                      const QList<double> &avgStream,
                      const QList<QList<double>> &distPercent, // 4 списка для оценок 2..5
                      const QList<double> &passPercentGroup,
                      const QList<double> &passPercentStream);
};
