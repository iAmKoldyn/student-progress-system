#pragma once

#include "histogramview.h"
#include "journal.h"

#include <QMainWindow>
#include <QScopedPointer>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <QStandardItemModel>
#include <QVector>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableView>

class QCloseEvent;
class TableView;

class TableView : public QTableView
{
    Q_OBJECT
public:
    explicit TableView(QWidget *parent = nullptr);

signals:
    void tripleClickedRow(int row);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    int m_lastRow = -1;
    int m_clickCount = 0;
    qint64 m_lastClickMs = 0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void createNew();
    void openFile();
    void saveFile();
    void saveFileAs();
    void saveReportAs();
    void saveChartAs();
    void addStudent();
    void removeStudent();
    void insertStudent();
    void sortStudents();
    void calculateGroupStats();
    void calculateStreamStats();
    void buildHistogram();
    void onItemChanged(QStandardItem *item);
    void onHeaderClicked(int section);
    void onRowsMoved(const QModelIndex &, int, int, const QModelIndex &, int);
    void addGroupToStream();
    void buildStreamFromFiles();
    void clearStream();
    void resizeSectionToContents(int section);
    void saveStreamReportAs();
    void saveStreamAs();
    void openStream();
    void applyFilter();
    void clearFilter();
    void updateFilterIndicator();

private:
    void setupUi();
    void setupMenus();
    bool maybeSave();
    void refreshModel();
    void setModified(bool modified);
    void updateWindowTitle();
    void sortDataByColumn(int column, Qt::SortOrder order);
    void showStatusTemp(const QString &text);

    QString chooseOpenFile();
    QString chooseSaveFile(const QString &filter, const QString &defaultSuffix);
    QString chooseOpenStreamFile();
    QString chooseSaveStreamFile();
    QVector<GroupJournal> streamGroups() const;
    QString streamSummary() const;
    bool ensureNameValid(const QString &text, const QString &context, QModelIndex focusIdx = QModelIndex());
    bool ensureTextValid(const QString &text, const QRegularExpression &re, const QString &context, QModelIndex focusIdx = QModelIndex());
    QString normalizeSurname(const QString &text) const;
    void updateStatsPanel();
    QString promptTextWithValidator(const QString &title, const QString &label, const QString &def, QValidator *validator, bool &ok);
    QString promptSurnameCyrillic(const QString &title, const QString &label, const QString &def, bool &ok);
    void refreshStreamTable();
    void saveAll();

    GroupJournal m_journal;
    QString m_currentFile;
    bool m_modified = false;
    bool m_updatingModel = false;
    Qt::SortOrder m_lastSortOrder = Qt::AscendingOrder;
    int m_lastSortColumn = 0;
    bool m_sortEnabled = false;
    QVector<GroupJournal> m_streamExtra;
    QStringList m_streamRejected;

    QTableView *m_table = nullptr;
    QStandardItemModel *m_model = nullptr;
    HistogramView *m_histogram = nullptr;
    QByteArray m_headerState;
    QLabel *m_filterIndicator = nullptr;
    QComboBox *m_filterMode = nullptr;
    QComboBox *m_filterSubject = nullptr;
    QSpinBox *m_filterMark = nullptr;
    QTabWidget *m_tabs = nullptr;
    QTableView *m_streamTable = nullptr;
    QStandardItemModel *m_streamModel = nullptr;

    QAction *m_actSave = nullptr;
    QAction *m_actClearFilter = nullptr;
};
