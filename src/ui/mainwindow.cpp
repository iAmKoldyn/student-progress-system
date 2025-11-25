#include "mainwindow.h"

#include "statistics.h"
#include "storage.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QMessageBox>
#include <QKeySequence>
#include <QDir>
#include <QPixmap>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QStyle>
#include <QStandardItem>
#include <QVBoxLayout>
#include <QStyledItemDelegate>
#include <QIntValidator>
#include <QIcon>
#include <QPair>
#include <QRegularExpression>
#include <QStringList>
#include <QFileInfo>
#include <QRegularExpressionValidator>
#include <QGuiApplication>
#include <QScreen>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QtSvg/QSvgGenerator>
#else
#include <QSvgGenerator>
#endif
#include <QDebug>
#include <QColor>
#include <QGroupBox>
#include <QPushButton>
#include <QLabel>
#include <QMenuBar>
#include <QPainter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QSpinBox>
#include <QSignalBlocker>
#include <QMouseEvent>
#include <QDateTime>

namespace
{
struct ScopedFlag
{
    explicit ScopedFlag(bool &ref) : flag(ref) { flag = true; }
    ~ScopedFlag() { flag = false; }
    bool &flag;
};


class ScoreDelegate : public QStyledItemDelegate
{
public:
    explicit ScoreDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        auto *edit = new QLineEdit(parent);
        edit->setValidator(new QIntValidator(2, 5, edit));
        return edit;
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override
    {
        auto *edit = qobject_cast<QLineEdit *>(editor);
        if (!edit)
            return;
        const QString text = edit->text().trimmed();
        if (text.isEmpty()) {
            model->setData(index, QVariant(), Qt::EditRole);
            return;
        }
        bool ok = false;
        int val = text.toInt(&ok);
        if (ok && val >= 2 && val <= 5)
            model->setData(index, val, Qt::EditRole);
    }
};

class NameDelegate : public QStyledItemDelegate
{
public:
    explicit NameDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        auto *edit = new QLineEdit(parent);
        auto *validator = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("^[А-Яа-яЁё\\s\\-\\.']{0,64}$")), edit);
        edit->setValidator(validator);
        return edit;
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override
    {
        auto *edit = qobject_cast<QLineEdit *>(editor);
        if (!edit)
            return;
        const QString text = edit->text().trimmed();
        model->setData(index, text, Qt::EditRole);
    }
};
} // namespace

TableView::TableView(QWidget *parent) : QTableView(parent) {}

void TableView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QModelIndex idx = indexAt(event->pos());
        // не выделяем строку ни при каком одиночном клике
        QTableView::mousePressEvent(event);
        if (selectionModel())
            selectionModel()->clearSelection();
        return;
    }
    QTableView::mousePressEvent(event);
}

void TableView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QModelIndex idx = indexAt(event->pos());
        if (idx.isValid() && idx.column() == 0 && selectionModel()) {
            auto oldBehavior = selectionBehavior();
            setSelectionBehavior(QAbstractItemView::SelectRows);
            selectionModel()->clearSelection();
            selectionModel()->select(idx, QItemSelectionModel::Select | QItemSelectionModel::Rows | QItemSelectionModel::Clear);
            setCurrentIndex(idx);
            setSelectionBehavior(oldBehavior);
        }
        event->accept();
        return;
    }
    QTableView::mouseDoubleClickEvent(event);
}

void TableView::keyPressEvent(QKeyEvent *event)
{
    QTableView::keyPressEvent(event);
    if (selectionModel())
        selectionModel()->clearSelection();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
}

void MainWindow::setupUi()
{
    const QRect screenRect = QGuiApplication::primaryScreen()->availableGeometry();
    resize(qMin(1000, screenRect.width()), qMin(640, screenRect.height()));
    setMinimumSize(qMin(800, screenRect.width() - 100), qMin(500, screenRect.height() - 100));
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(splitter);

    QWidget *tableContainer = new QWidget(splitter);
    QVBoxLayout *tableLayout = new QVBoxLayout(tableContainer);
    tableLayout->setContentsMargins(0, 0, 0, 0);

    m_tabs = new QTabWidget(tableContainer);
    tableLayout->addWidget(m_tabs);

    // Основная таблица группы
    m_table = new TableView(m_tabs);
    m_model = new QStandardItemModel(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setDragDropMode(QAbstractItemView::NoDragDrop);
    m_table->setDefaultDropAction(Qt::IgnoreAction);
    m_table->setDragDropOverwriteMode(false);
    m_table->setDropIndicatorShown(false);
    m_table->horizontalHeader()->setSectionsMovable(true);
    {
        QPalette pal = m_table->palette();
        pal.setColor(QPalette::Highlight, QColor("#7CFF7C"));
        pal.setColor(QPalette::HighlightedText, Qt::black);
        m_table->setPalette(pal);
    }
    connect(m_table->horizontalHeader(), &QHeaderView::sectionMoved, this, [this]() {
        if (m_table)
            m_headerState = m_table->horizontalHeader()->saveState();
    });
    connect(m_table->horizontalHeader(), &QHeaderView::sectionResized, this, [this]() {
        if (m_table)
            m_headerState = m_table->horizontalHeader()->saveState();
    });
    m_table->setWordWrap(true);
    m_table->verticalHeader()->setDefaultSectionSize(28);
    m_table->setSortingEnabled(false);
    connect(m_model, &QStandardItemModel::itemChanged, this, &MainWindow::onItemChanged);
    connect(m_table->horizontalHeader(), &QHeaderView::sectionClicked, this, &MainWindow::onHeaderClicked);
    connect(m_table->horizontalHeader(), &QHeaderView::sectionDoubleClicked, this, &MainWindow::resizeSectionToContents);
    connect(m_model, &QStandardItemModel::rowsMoved, this, &MainWindow::onRowsMoved);
    connect(m_table, &QTableView::doubleClicked, this, [this](const QModelIndex &idx) {
        if (!idx.isValid() || idx.column() != 0)
            return;
        m_table->selectionModel()->select(idx, QItemSelectionModel::Select | QItemSelectionModel::Rows | QItemSelectionModel::Clear);
        m_table->setCurrentIndex(idx);
    });
    connect(static_cast<TableView *>(m_table), &TableView::tripleClickedRow, this, [this](int row) {
        if (!m_model || row < 0 || row >= m_model->rowCount())
            return;
        QModelIndex idx = m_model->index(row, 0);
        m_table->selectionModel()->select(idx, QItemSelectionModel::Select | QItemSelectionModel::Rows | QItemSelectionModel::Clear);
        m_table->setCurrentIndex(idx);
    });
    m_tabs->addTab(m_table, tr("Группа"));

    // Таблица потока (просмотр, read-only)
    m_streamTable = new QTableView(m_tabs);
    m_streamModel = new QStandardItemModel(this);
    m_streamTable->setModel(m_streamModel);
    m_streamTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_streamTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_streamTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_streamTable->horizontalHeader()->setStretchLastSection(true);
    m_streamTable->verticalHeader()->setDefaultSectionSize(24);
    m_streamTable->setWordWrap(true);
    {
        QPalette pal = m_streamTable->palette();
        pal.setColor(QPalette::Highlight, QColor("#7CFF7C"));
        pal.setColor(QPalette::HighlightedText, Qt::black);
        m_streamTable->setPalette(pal);
    }
    m_tabs->addTab(m_streamTable, tr("Поток"));
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int) { updateStatsPanel(); });

    m_histogram = new HistogramView(splitter);
    m_histogram->hide(); // показываем только после явной команды построить график

    QWidget *rightPanel = new QWidget(splitter);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(6, 6, 6, 6);

    QHBoxLayout *filterLayout = new QHBoxLayout();
    m_filterMode = new QComboBox(rightPanel);
    m_filterMode->addItem(tr("Фамилия"));
    m_filterMode->addItem(tr("Оценка по предмету ≥"));
    filterLayout->addWidget(m_filterMode);
    auto *filterEdit = new QLineEdit(rightPanel);
    filterEdit->setObjectName(QStringLiteral("filterEdit"));
    filterLayout->addWidget(filterEdit);
    m_filterSubject = new QComboBox(rightPanel);
    filterLayout->addWidget(m_filterSubject);
    m_filterMark = new QSpinBox(rightPanel);
    m_filterMark->setRange(2, 5);
    m_filterMark->setValue(3);
    filterLayout->addWidget(m_filterMark);
    auto *filterApply = new QPushButton(tr("Применить"), rightPanel);
    filterLayout->addWidget(filterApply);
    auto *filterClear = new QPushButton(tr("Сброс"), rightPanel);
    filterLayout->addWidget(filterClear);
    m_filterIndicator = new QLabel(tr("Фильтр: нет"), rightPanel);
    rightLayout->addWidget(m_filterIndicator);
    connect(filterApply, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(filterClear, &QPushButton::clicked, this, &MainWindow::clearFilter);
    rightLayout->addLayout(filterLayout);

    auto *statsBox = new QGroupBox(tr("Статистика"), rightPanel);
    QVBoxLayout *statsLayout = new QVBoxLayout(statsBox);
    auto *statsText = new QPlainTextEdit(statsBox);
    statsText->setObjectName(QStringLiteral("statsText"));
    statsText->setReadOnly(true);
    statsLayout->addWidget(statsText);
    rightLayout->addWidget(statsBox);

    splitter->addWidget(tableContainer);
    splitter->addWidget(m_histogram);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 1);

    setupMenus();
    statusBar()->showMessage(tr("Готово"));
    setModified(false);
}

void MainWindow::setupMenus()
{
    QIcon iconNew(QStringLiteral(":/icon_new.png"));
    QIcon iconOpen(QStringLiteral(":/icon_open.png"));
    QIcon iconSave(QStringLiteral(":/icon_save.png"));
    QIcon iconQuit(QStringLiteral(":/icon_exit.png"));
    QIcon iconChart(QStringLiteral(":/icon_chart.png"));
    QIcon iconReport(QStringLiteral(":/icon_report.png"));

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    auto addIcon = [this](QMenu *m, const QIcon &ic, const QString &text, const QKeySequence &sc, auto slot) {
        return m->addAction(ic, text, sc, this, slot);
    };
    auto addText = [this](QMenu *m, const QString &text, const QKeySequence &sc, auto slot) {
        return m->addAction(text, sc, this, slot);
    };
#else
    auto addIcon = [this](QMenu *m, const QIcon &ic, const QString &text, const QKeySequence &sc, auto slot) {
        QAction *a = m->addAction(ic, text, this, slot);
        a->setShortcut(sc);
        return a;
    };
    auto addText = [this](QMenu *m, const QString &text, const QKeySequence &sc, auto slot) {
        QAction *a = m->addAction(text, this, slot);
        a->setShortcut(sc);
        return a;
    };
#endif

    auto *fileMenu = menuBar()->addMenu(tr("Файл"));
    fileMenu->addSection(tr("Исходные данные"));
    addIcon(fileMenu, iconNew, tr("Создать"), QKeySequence::New, &MainWindow::createNew);
    addIcon(fileMenu, iconOpen, tr("Открыть…"), QKeySequence::Open, &MainWindow::openFile);
    m_actSave = addIcon(fileMenu, iconSave, tr("Сохранить"), QKeySequence::Save, &MainWindow::saveFile);
    addText(fileMenu, tr("Сохранить как…"), QKeySequence::SaveAs, &MainWindow::saveFileAs);
    fileMenu->addSection(tr("Завершение"));
    addIcon(fileMenu, iconQuit, tr("Завершение работы"), QKeySequence::Quit, &QWidget::close);

    auto *editMenu = menuBar()->addMenu(tr("Редактирование"));
    addText(editMenu, tr("Добавить студента"), QKeySequence(Qt::CTRL | Qt::Key_D), &MainWindow::addStudent);
    addText(editMenu, tr("Вставить студента"), QKeySequence(Qt::CTRL | Qt::Key_I), &MainWindow::insertStudent);
    addText(editMenu, tr("Удалить студента"), QKeySequence::Delete, &MainWindow::removeStudent);

    auto *resultMenu = menuBar()->addMenu(tr("Результаты"));
    addText(resultMenu, tr("Рассчитать средние (группа)"), QKeySequence(Qt::CTRL | Qt::Key_R), &MainWindow::calculateGroupStats);
    addText(resultMenu, tr("Рассчитать средние (поток)"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R), &MainWindow::calculateStreamStats);
    addIcon(resultMenu, iconChart, tr("Построить гистограмму"), QKeySequence(Qt::CTRL | Qt::Key_G), &MainWindow::buildHistogram);
    resultMenu->addAction(tr("Скрыть гистограмму"), this, [this]() {
        if (m_histogram)
            m_histogram->hide();
    });
    resultMenu->addSeparator();
    resultMenu->addAction(iconReport, tr("Сохранить отчёт по группе"), this, &MainWindow::saveReportAs);
    resultMenu->addAction(tr("Сохранить отчёт по потоку…"), this, &MainWindow::saveStreamReportAs);
    resultMenu->addAction(iconChart, tr("Сохранить график как…"), this, &MainWindow::saveChartAs);
    resultMenu->addSeparator();
    resultMenu->addAction(tr("Добавить группу в поток…"), this, &MainWindow::addGroupToStream);
    resultMenu->addAction(tr("Собрать поток из файлов…"), this, &MainWindow::buildStreamFromFiles);
    resultMenu->addAction(tr("Открыть поток…"), this, &MainWindow::openStream);
    resultMenu->addAction(tr("Сохранить поток как…"), this, &MainWindow::saveStreamAs);
    resultMenu->addAction(tr("Сохранить всё (группа+поток)…"), this, &MainWindow::saveAll);
    resultMenu->addAction(tr("Очистить поток"), this, &MainWindow::clearStream);
}

void MainWindow::refreshModel()
{
    QByteArray prevHeaderState;
    if (m_table && m_table->horizontalHeader())
        prevHeaderState = m_table->horizontalHeader()->saveState();
    if (!m_headerState.isEmpty())
        prevHeaderState = m_headerState;

    m_updatingModel = true;
    m_model->clear();

    const int cols = m_journal.subjectCount() + 2; // ID + Студент + предметы
    const int rows = m_journal.studentCount();
    m_model->setColumnCount(cols);
    m_model->setRowCount(rows);

    QStringList headers;
    headers << (m_journal.groupName().isEmpty() ? tr("ID") : m_journal.groupName());
    headers << tr("Студент");
    for (int i = 0; i < m_journal.subjectCount(); ++i) {
        headers << QStringLiteral("%1. %2").arg(i + 1).arg(m_journal.subjects().at(i).name);
    }
    m_model->setHorizontalHeaderLabels(headers);

    for (int row = 0; row < rows; ++row) {
        const auto &st = m_journal.students().at(row);
        auto *itemIdx = new QStandardItem(st.id);
        itemIdx->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_model->setItem(row, 0, itemIdx);

        auto *itemSurname = new QStandardItem(st.surname);
        m_model->setItem(row, 1, itemSurname);

        for (int col = 0; col < m_journal.subjectCount(); ++col) {
            int mark = st.marks.value(col, 0);
            auto *item = new QStandardItem(mark == 0 ? QString() : QString::number(mark));
            item->setTextAlignment(Qt::AlignCenter);
            m_model->setItem(row, col + 2, item);
        }
    }

    const bool hadHeaderState = !prevHeaderState.isEmpty();

    // делегаты для оценок
    for (int c = 2; c < cols; ++c)
        m_table->setItemDelegateForColumn(c, new ScoreDelegate(m_table));
    // фиксированный столбец ID
    m_table->setColumnWidth(0, 40);
    m_table->setColumnHidden(0, false);
    // делегат для фамилии
    m_table->setItemDelegateForColumn(1, new NameDelegate(m_table));

    if (!hadHeaderState)
        m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSortIndicatorShown(m_sortEnabled);
    if (m_sortEnabled)
        m_table->horizontalHeader()->setSortIndicator(m_lastSortColumn, m_lastSortOrder);
    if (!prevHeaderState.isEmpty()) {
        m_table->horizontalHeader()->restoreState(prevHeaderState);
        m_headerState = prevHeaderState;
    }
    m_updatingModel = false;
    updateStatsPanel();
    if (m_filterSubject) {
        m_filterSubject->clear();
        for (const auto &s : m_journal.subjects())
            m_filterSubject->addItem(s.name);
    }
    refreshStreamTable();
}

QString MainWindow::promptTextWithValidator(const QString &title, const QString &label, const QString &def, QValidator *validator, bool &ok)
{
    QDialog dlg(this);
    dlg.setWindowTitle(title);
    QVBoxLayout layout(&dlg);
    QLabel lbl(label, &dlg);
    layout.addWidget(&lbl);
    QLineEdit line(&dlg);
    line.setText(def);
    if (validator)
        line.setValidator(validator);
    layout.addWidget(&line);
    QDialogButtonBox box(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, &dlg);
    layout.addWidget(&box);
    QObject::connect(&box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(&box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    ok = dlg.exec() == QDialog::Accepted;
    return line.text();
}

QString MainWindow::promptSurnameCyrillic(const QString &title, const QString &label, const QString &def, bool &ok)
{
    QRegularExpressionValidator validator(QRegularExpression(QStringLiteral("^[А-Яа-яЁё\\s\\-\\.']{1,64}$")));
    return promptTextWithValidator(title, label, def, &validator, ok);
}

void MainWindow::refreshStreamTable()
{
    if (!m_streamTable || !m_streamModel)
        return;
    auto stream = streamGroups();
    if (stream.size() <= 1) {
        m_streamModel->clear();
        if (m_tabs)
            m_tabs->setTabEnabled(1, false);
        return;
    }
    if (m_tabs)
        m_tabs->setTabEnabled(1, true);
    m_streamModel->clear();
    int cols = m_journal.subjectCount() + 3; // ID, Группа, Фамилия + предметы
    m_streamModel->setColumnCount(cols);
    QStringList headers;
    headers << tr("ID") << tr("Группа") << tr("Студент");
    for (int i = 0; i < m_journal.subjectCount(); ++i)
        headers << QStringLiteral("%1. %2").arg(i + 1).arg(m_journal.subjects().at(i).name);
    m_streamModel->setHorizontalHeaderLabels(headers);

    int row = 0;
    for (const auto &g : stream) {
        for (const auto &st : g.students()) {
            m_streamModel->insertRow(row);
            m_streamModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
            m_streamModel->setItem(row, 1, new QStandardItem(g.groupName()));
            m_streamModel->setItem(row, 2, new QStandardItem(st.surname));
            for (int c = 0; c < g.subjectCount(); ++c) {
                auto *it = new QStandardItem(st.marks.value(c, 0) == 0 ? QString() : QString::number(st.marks[c]));
                if (st.marks.value(c, 0) > 0 && st.marks[c] < 3)
                    it->setBackground(Qt::red);
                m_streamModel->setItem(row, c + 3, it);
            }
            ++row;
        }
    }
    m_streamTable->resizeColumnsToContents();
    m_streamTable->horizontalHeader()->setStretchLastSection(true);
}

void MainWindow::createNew()
{
    if (!maybeSave())
        return;

    GroupJournal journal;

    bool ok = false;
    // хотя бы одна буква, допускаем цифры/пробел/-.'
    // хотя бы одна буква, допускаем цифры/пробел/-.'
    auto *groupNameValidator = new QRegularExpressionValidator(QRegularExpression(QStringLiteral("^(?=.*\\p{L})[\\p{L}\\d\\s\\-\\.']{1,64}$")), this);
    QString groupName;
    while (true) {
        groupName = promptTextWithValidator(tr("Новый журнал"), tr("Название группы:"), QString(), groupNameValidator, ok);
        if (!ok)
            return;
        if (ensureTextValid(groupName, QRegularExpression(QStringLiteral("^(?=.*\\p{L})[\\p{L}\\d\\s\\-\\.']{1,64}$")), tr("Название группы")))
            break;
        QMessageBox::warning(this, tr("Ошибка ввода"), tr("Введите название группы (буквы/цифры, до 64 символов)."));
    }
    journal.setGroupName(groupName.trimmed());

    int subjectsCount = QInputDialog::getInt(this, tr("Новый журнал"),
                                             tr("Количество предметов (1-%1):").arg(GroupJournal::kMaxSubjects),
                                             3, 1, GroupJournal::kMaxSubjects, 1, &ok);
    if (!ok)
        return;

    QVector<Subject> subjects;
    subjects.reserve(subjectsCount);
    for (int i = 0; i < subjectsCount; ++i) {
        QString subject;
        while (true) {
            subject = promptTextWithValidator(tr("Предмет"),
                                              tr("Название предмета %1:").arg(i + 1),
                                              QString(), groupNameValidator, ok);
            if (!ok)
                return;
            if (ensureTextValid(subject, QRegularExpression(QStringLiteral("^(?=.*\\p{L})[\\p{L}\\d\\s\\-\\.']{1,64}$")), tr("Название предмета")))
                break;
            QMessageBox::warning(this, tr("Ошибка ввода"), tr("Название предмета должно содержать буквы/цифры, до 64 символов."));
        }
        subjects.append({subject.trimmed()});
    }
    journal.setSubjects(subjects);

    int studentsCount = QInputDialog::getInt(this, tr("Новый журнал"),
                                             tr("Количество студентов (1-%1):").arg(GroupJournal::kMaxStudents),
                                             5, 1, GroupJournal::kMaxStudents, 1, &ok);
    if (!ok)
        return;

    for (int i = 0; i < studentsCount; ++i) {
        QString surname;
        while (true) {
            surname = promptSurnameCyrillic(tr("Студент"),
                                            tr("Фамилия студента %1:").arg(i + 1),
                                            QString(), ok);
            if (!ok)
                return;
            surname = normalizeSurname(surname);
            if (ensureNameValid(surname, tr("Фамилия")))
                break;
            QMessageBox::warning(this, tr("Ошибка ввода"), tr("Фамилия должна быть на русском языке (до 64 символов)."));
        }
        surname = surname.trimmed();
        journal.addStudentSorted(surname);
    }

    m_journal = journal;
    m_currentFile.clear();
    m_streamExtra.clear();
    m_streamRejected.clear();
    setModified(true);
    refreshModel();
}

QString MainWindow::chooseOpenFile()
{
    QFileDialog dialog(this, tr("Открыть журнал"));
    dialog.setNameFilter(tr("Журнал (*.bin *.dat);;Все файлы (*)"));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setDirectory(QDir::homePath());
    if (dialog.exec() == QDialog::Accepted)
        return dialog.selectedFiles().first();
    return {};
}

QString MainWindow::chooseSaveFile(const QString &filter, const QString &defaultSuffix)
{
    QFileDialog dialog(this, tr("Сохранить файл"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilter(filter);
    dialog.setDefaultSuffix(defaultSuffix);
    dialog.setOption(QFileDialog::DontConfirmOverwrite, false);
    dialog.setDirectory(QDir::homePath());
    if (dialog.exec() == QDialog::Accepted)
        return dialog.selectedFiles().first();
    return {};
}

QString MainWindow::chooseOpenStreamFile()
{
    QFileDialog dialog(this, tr("Открыть поток"));
    dialog.setNameFilter(tr("Файл потока (*.flow);;Все файлы (*)"));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setDirectory(QDir::homePath());
    if (dialog.exec() == QDialog::Accepted)
        return dialog.selectedFiles().first();
    return {};
}

QString MainWindow::chooseSaveStreamFile()
{
    QFileDialog dialog(this, tr("Сохранить поток"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilter(tr("Файл потока (*.flow)"));
    dialog.setDefaultSuffix(QStringLiteral("flow"));
    dialog.setDirectory(QDir::homePath());
    if (dialog.exec() == QDialog::Accepted)
        return dialog.selectedFiles().first();
    return {};
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;

    const QString file = chooseOpenFile();
    if (file.isEmpty())
        return;

    QString err;
    if (!Storage::loadJournal(m_journal, file, err)) {
        QMessageBox::warning(this, tr("Ошибка"), err);
        return;
    }
    m_streamExtra.clear();
    m_streamRejected.clear();
    m_currentFile = file;
    setModified(false);
    refreshModel();
    updateWindowTitle();
    statusBar()->showMessage(tr("Файл загружен: %1").arg(file), 3000);
}

void MainWindow::saveFile()
{
    if (m_currentFile.isEmpty()) {
        saveFileAs();
        return;
    }

    QString err;
    if (!Storage::saveJournal(m_journal, m_currentFile, err)) {
        QMessageBox::warning(this, tr("Ошибка сохранения"), err);
        return;
    }
    setModified(false);
    statusBar()->showMessage(tr("Сохранено: %1").arg(m_currentFile), 3000);
    if (!m_streamExtra.isEmpty())
        showStatusTemp(tr("Внимание: поток (доп. группы) не сохраняется."));
}

void MainWindow::saveFileAs()
{
    const QString file = chooseSaveFile(tr("Журнал (*.bin *.dat)"), QStringLiteral("bin"));
    if (file.isEmpty())
        return;
    m_currentFile = file;
    saveFile();
}

void MainWindow::saveReportAs()
{
    if (m_journal.subjectCount() == 0) {
        QMessageBox::warning(this, tr("Отчёт"), tr("Нет загруженной группы для отчёта."));
        return;
    }
    const QString file = chooseSaveFile(tr("Текстовый отчёт (*.txt)"), QStringLiteral("txt"));
    if (file.isEmpty())
        return;
    QString err;
    if (!Storage::saveReportTxt(m_journal, streamGroups(), m_streamRejected, file, err)) {
        QMessageBox::warning(this, tr("Ошибка отчёта"), err);
        return;
    }
    statusBar()->showMessage(tr("Отчёт сохранён: %1").arg(file), 3000);
}

void MainWindow::saveStreamReportAs()
{
    auto groups = streamGroups();
    if (groups.size() < 2) {
        QMessageBox::warning(this, tr("Отчёт по потоку"), tr("Нет дополнительных групп в потоке."));
        return;
    }
    const QString file = chooseSaveFile(tr("Отчёт по потоку (*.txt)"), QStringLiteral("txt"));
    if (file.isEmpty())
        return;
    QString err;
    if (!Storage::saveStreamReportTxt(groups, m_streamRejected, file, err)) {
        QMessageBox::warning(this, tr("Ошибка отчёта"), err);
        return;
    }
    statusBar()->showMessage(tr("Отчёт по потоку сохранён: %1").arg(file), 3000);
}

void MainWindow::saveChartAs()
{
    const QString file = chooseSaveFile(tr("Изображение (*.png *.svg)"), QStringLiteral("png"));
    if (file.isEmpty())
        return;
    bool ok = false;
    if (file.endsWith(".svg", Qt::CaseInsensitive)) {
        QSvgGenerator gen;
        gen.setFileName(file);
        gen.setSize(m_histogram->size());
        gen.setViewBox(m_histogram->rect());
        QPainter painter(&gen);
        m_histogram->render(&painter);
        ok = true;
    } else {
        QPixmap pm = m_histogram->grab();
        ok = pm.save(file);
    }
    if (!ok) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Не удалось сохранить изображение."));
        return;
    }
    statusBar()->showMessage(tr("График сохранён: %1").arg(file), 3000);
}

void MainWindow::saveStreamAs()
{
    const auto groups = streamGroups();
    if (groups.isEmpty()) {
        QMessageBox::warning(this, tr("Поток"), tr("Нет групп для сохранения."));
        return;
    }
    const QString file = chooseSaveStreamFile();
    if (file.isEmpty())
        return;
    QString err;
    if (!Storage::saveStream(groups, file, err)) {
        QMessageBox::warning(this, tr("Поток"), err);
        return;
    }
    showStatusTemp(tr("Поток сохранён: %1").arg(file));
}

void MainWindow::saveAll()
{
    if (m_journal.subjectCount() == 0) {
        QMessageBox::warning(this, tr("Сохранение"), tr("Нет текущей группы для сохранения."));
        return;
    }
    QString base = chooseSaveFile(tr("Базовое имя (*.bin)"), QStringLiteral("bin"));
    if (base.isEmpty())
        return;
    QString err;
    if (!Storage::saveJournal(m_journal, base, err)) {
        QMessageBox::warning(this, tr("Сохранение"), err);
        return;
    }
    auto groups = streamGroups();
    if (groups.size() > 1) {
        QString flowName = base;
        if (flowName.endsWith(".bin", Qt::CaseInsensitive))
            flowName.chop(4);
        flowName += ".flow";
        if (!Storage::saveStream(groups, flowName, err)) {
            QMessageBox::warning(this, tr("Сохранение потока"), err);
            return;
        }
    }
    showStatusTemp(tr("Сохранено всё: %1 (+ поток при наличии)").arg(base));
    setModified(false);
}

void MainWindow::openStream()
{
    if (!maybeSave())
        return;
    const QString file = chooseOpenStreamFile();
    if (file.isEmpty())
        return;
    QVector<GroupJournal> loaded;
    QString err;
    if (!Storage::loadStream(loaded, file, err)) {
        QMessageBox::warning(this, tr("Поток"), err);
        return;
    }
    if (loaded.isEmpty()) {
        QMessageBox::warning(this, tr("Поток"), tr("Файл потока пуст."));
        return;
    }
    m_journal = loaded.first();
    m_streamExtra.clear();
    m_streamRejected.clear();
    for (int i = 1; i < loaded.size(); ++i) {
        const auto &g = loaded.at(i);
        bool okSubs = (g.subjectCount() == m_journal.subjectCount());
        if (okSubs) {
            for (int j = 0; j < g.subjectCount(); ++j) {
                if (g.subjects().at(j).name != m_journal.subjects().at(j).name) {
                    okSubs = false;
                    break;
                }
            }
        }
        if (okSubs)
            m_streamExtra.append(g);
        else
            m_streamRejected << tr("Группа %1").arg(i + 1);
    }
    m_currentFile.clear();
    setModified(false);
    refreshModel();
    updateWindowTitle();
    showStatusTemp(tr("Поток загружен (%1 групп).").arg(loaded.size()));
}

void MainWindow::addStudent()
{
    if (m_journal.subjectCount() == 0) {
        QMessageBox::warning(this, tr("Нет группы"),
                             tr("Сначала создайте или откройте группу, чтобы добавить студентов."));
        return;
    }
    bool ok = false;
    QString surname;
    while (true) {
        surname = promptSurnameCyrillic(tr("Добавить студента"), tr("Фамилия:"), QString(), ok);
        if (!ok)
            return;
        surname = normalizeSurname(surname);
        if (ensureNameValid(surname, tr("Фамилия")))
            break;
        QMessageBox::warning(this, tr("Ошибка ввода"), tr("Фамилия должна быть на русском языке (до 64 символов)."));
    }
    if (!m_journal.addStudentSorted(surname.trimmed())) {
        QMessageBox::warning(this, tr("Лимит"), tr("Достигнуто максимальное число студентов."));
        return;
    }
    refreshModel();
    setModified(true);
    // после удаления обновляем фильтр/видимость, чтобы не вернулись скрытые строки
    clearFilter();
}

void MainWindow::insertStudent()
{
    if (m_journal.subjectCount() == 0) {
        QMessageBox::warning(this, tr("Нет группы"),
                             tr("Сначала создайте или откройте группу, чтобы вставить студентов."));
        return;
    }
    bool ok = false;
    QString surname;
    while (true) {
        surname = promptSurnameCyrillic(tr("Вставить студента"), tr("Фамилия:"), QString(), ok);
        if (!ok)
            return;
        surname = normalizeSurname(surname);
        if (ensureNameValid(surname, tr("Фамилия")))
            break;
        QMessageBox::warning(this, tr("Ошибка ввода"), tr("Фамилия должна быть на русском языке (до 64 символов)."));
    }
    // вставка в позицию с сохранением текущего порядка (если сортировка выкл)
    int row = m_table->currentIndex().isValid() ? m_table->currentIndex().row() : m_journal.studentCount();
    if (m_sortEnabled) {
        QMessageBox::information(this, tr("Внимание"),
                                 tr("Сортировка включена. Вставка будет выполнена по алфавиту."));
        if (!m_journal.addStudentSorted(surname.trimmed())) {
            QMessageBox::warning(this, tr("Лимит"), tr("Не удалось вставить студента."));
            return;
        }
    } else {
        if (!m_journal.insertStudent(row, surname.trimmed())) {
            QMessageBox::warning(this, tr("Лимит"), tr("Не удалось вставить студента."));
            return;
        }
    }
    refreshModel();
    setModified(true);
}

void MainWindow::removeStudent()
{
    if (m_journal.subjectCount() == 0) {
        QMessageBox::warning(this, tr("Нет группы"),
                             tr("Сначала создайте или откройте группу, чтобы удалять студентов."));
        return;
    }
    const auto rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return;
    QStringList names;
    for (const auto &idx : rows) {
        const QString id = m_model->item(idx.row(), 0)->text();
        const QString surname = m_model->item(idx.row(), 1) ? m_model->item(idx.row(), 1)->text() : QString();
        names << tr("%1 (%2)").arg(surname, id);
    }
    QString question;
    if (rows.size() == 1)
        question = tr("Удалить студента %1?").arg(names.first());
    else
        question = tr("Удалить %1 студентов?\n%2").arg(rows.size()).arg(names.join(", "));
    auto res = QMessageBox::question(this, tr("Удаление"), question, QMessageBox::Yes | QMessageBox::No);
    if (res != QMessageBox::Yes)
        return;
    // remove from bottom to top
    QList<int> rowNums;
    for (const auto &idx : rows)
        rowNums << idx.row();
    std::sort(rowNums.begin(), rowNums.end(), std::greater<int>());
    for (int r : rowNums)
        m_journal.removeStudent(r);
    refreshModel();
    setModified(true);
}

void MainWindow::sortStudents()
{
    m_journal.sortBySurname();
    refreshModel();
    setModified(true);
}

void MainWindow::calculateGroupStats()
{
    if (m_journal.subjectCount() == 0 || m_journal.studentCount() == 0) {
        QMessageBox::information(this, tr("Рассчёт"), tr("Нет данных для расчёта."));
        return;
    }
    QStringList lines;
    lines << tr("Средние баллы по предметам:");
    for (int i = 0; i < m_journal.subjectCount(); ++i) {
        lines << QStringLiteral("  %1: %2")
                     .arg(m_journal.subjects().at(i).name)
                     .arg(m_journal.averageBySubject(i), 0, 'f', 2);
    }
    lines << tr("Средний балл по всем экзаменам: %1").arg(m_journal.averageAll(), 0, 'f', 2);
    QMessageBox::information(this, tr("Результаты (группа)"), lines.join("\n"));
}

void MainWindow::calculateStreamStats()
{
    auto stream = streamGroups();
    if (stream.size() < 2) {
        QMessageBox::information(this, tr("Рассчёт"), tr("Нет потока: добавьте группы."));
        return;
    }
    QStringList lines;
    lines << tr("Поток (%1 групп):").arg(stream.size());
    for (int i = 0; i < stream.first().subjectCount(); ++i) {
        lines << QStringLiteral("  %1: %2")
                     .arg(stream.first().subjects().at(i).name)
                     .arg(Statistics::averageBySubjectStream(stream, i), 0, 'f', 2);
    }
    lines << tr("Средний балл по всем экзаменам (поток): %1")
                .arg(Statistics::averageAllStream(stream), 0, 'f', 2);
    QMessageBox::information(this, tr("Результаты (поток)"), lines.join("\n"));
}

void MainWindow::buildHistogram()
{
    if (m_journal.subjectCount() == 0)
        return;
    QStringList cats;
    QList<double> vals;
    QList<double> avgStream;
    QList<QList<double>> dist(4);
    QList<double> passGroup;
    QList<double> passStream;

    auto stream = streamGroups();
    bool hasStream = stream.size() > 1;

    for (int i = 0; i < m_journal.subjectCount(); ++i) {
        cats << m_journal.subjects().at(i).name;
        // средний балл группы
        vals << m_journal.averageBySubject(i);

        // распределение оценок и доля сдавших по группе
        int cnt2 = 0, cnt3 = 0, cnt4 = 0, cnt5 = 0, total = 0;
        for (const auto &st : m_journal.students()) {
            int mark = st.marks.value(i, 0);
            if (mark > 0) {
                ++total;
                if (mark == 2) ++cnt2;
                else if (mark == 3) ++cnt3;
                else if (mark == 4) ++cnt4;
                else if (mark == 5) ++cnt5;
            }
        }
        double denom = total == 0 ? 1.0 : static_cast<double>(total);
        dist[0] << (100.0 * cnt2 / denom);
        dist[1] << (100.0 * cnt3 / denom);
        dist[2] << (100.0 * cnt4 / denom);
        dist[3] << (100.0 * cnt5 / denom);
        passGroup << (total == 0 ? 0.0 : (100.0 * (total - cnt2) / denom));

        if (hasStream) {
            avgStream << Statistics::averageBySubjectStream(stream, i);
            int sCnt2 = 0, sCnt3 = 0, sCnt4 = 0, sCnt5 = 0, sTotal = 0;
            for (const auto &g : stream) {
                for (const auto &st : g.students()) {
                    int mark = st.marks.value(i, 0);
                    if (mark > 0) {
                        ++sTotal;
                        if (mark == 2) ++sCnt2;
                        else if (mark == 3) ++sCnt3;
                        else if (mark == 4) ++sCnt4;
                        else if (mark == 5) ++sCnt5;
                    }
                }
            }
            double sDenom = sTotal == 0 ? 1.0 : static_cast<double>(sTotal);
            passStream << (sTotal == 0 ? 0.0 : (100.0 * (sTotal - sCnt2) / sDenom));
        }
    }

    m_histogram->showAdvanced(tr("Результаты по предметам"), cats, vals, hasStream ? avgStream : QList<double>(),
                              dist, passGroup, hasStream ? passStream : QList<double>());
    m_histogram->show();
}

void MainWindow::onItemChanged(QStandardItem *item)
{
    if (m_updatingModel || !item)
        return;
    if (item->model() != m_model)
        return;
    QSignalBlocker guard(m_model);
    ScopedFlag scoped(m_updatingModel);
    const int row = item->row();
    const int col = item->column();
    if (row < 0 || col < 0)
        return;
    if (row >= m_model->rowCount() || col >= m_model->columnCount()) {
        refreshModel();
        return;
    }
    if (row >= m_journal.studentCount()) {
        // рассинхрон модели и данных — перерисуем и выйдем
        refreshModel();
        return;
    }

    if (col == 0) { // номер строки, не редактируем
        return;
    }

    if (col == 1) {
        QString surname = normalizeSurname(item->text());
        if (!ensureNameValid(surname, tr("Фамилия"), item->index())) {
            m_updatingModel = true;
            if (row < m_journal.students().size())
                item->setText(m_journal.students().at(row).surname);
            m_updatingModel = false;
            return;
        }
        if (item->text() != surname) {
            m_updatingModel = true;
            item->setText(surname);
            m_updatingModel = false;
        }
        m_journal.setSurname(row, surname);
    } else {
        const int subj = col - 2;
        if (subj < 0 || subj >= m_journal.subjectCount()) {
            refreshModel();
            return;
        }
        const QString text = item->text().trimmed();
        if (text.isEmpty()) {
            m_journal.setMark(row, subj, 0);
        } else {
            bool ok = false;
            int val = text.toInt(&ok);
            if (ok && val >= 2 && val <= 5) {
                int oldVal = (row < m_journal.students().size() && subj < m_journal.subjectCount())
                                 ? m_journal.students().at(row).marks.value(subj, 0)
                                 : -1;
                if (!m_journal.setMark(row, subj, val)) {
                    showStatusTemp(tr("Ошибка записи оценки."));
                    refreshModel();
                    return;
                }
                const QString subjName = (subj >= 0 && subj < m_journal.subjectCount())
                                             ? m_journal.subjects().at(subj).name
                                             : QStringLiteral("?");
                const QString studentName = (row >= 0 && row < m_journal.students().size())
                                                ? m_journal.students().at(row).surname
                                                : QStringLiteral("?");
                qDebug() << "[mark]" << studentName << "col" << subj << subjName << "old" << oldVal << "new" << val;
                item->setData(QVariant(), Qt::BackgroundRole);
            } else {
                item->setText(QString());
                item->setData(QColor(Qt::red), Qt::BackgroundRole);
                showStatusTemp(tr("Оценка должна быть от 2 до 5."));
            }
        }
    }
    setModified(true);
}

void MainWindow::onHeaderClicked(int section)
{
    QAbstractItemView::SelectionMode oldMode = QAbstractItemView::ExtendedSelection;
    if (m_table) {
        oldMode = m_table->selectionMode();
        m_table->setSelectionMode(QAbstractItemView::NoSelection);
        m_table->clearSelection();
        if (m_table->selectionModel())
            m_table->selectionModel()->clearCurrentIndex();
    }
    // не сортируем/не фильтруем по столбцу ID
    if (section == 0) {
        if (m_table)
            m_table->setSelectionMode(oldMode);
        return;
    }
    // цикл: по умолчанию -> возрастание -> убывание -> по умолчанию
    if (!m_sortEnabled || m_lastSortColumn != section) {
        // переход из "по умолчанию" в возрастание
        m_sortEnabled = true;
        m_lastSortColumn = section;
        m_lastSortOrder = Qt::AscendingOrder;
        sortDataByColumn(section, m_lastSortOrder);
        return;
    }

    if (m_lastSortOrder == Qt::AscendingOrder) {
        m_lastSortOrder = Qt::DescendingOrder;
        sortDataByColumn(section, m_lastSortOrder);
        return;
    }

    // убывание -> сброс к исходному порядку
    m_sortEnabled = false;
    m_lastSortOrder = Qt::AscendingOrder;
    m_journal.restoreOrder();
    refreshModel();
    m_table->horizontalHeader()->setSortIndicatorShown(false);
    if (m_table)
        m_table->setSelectionMode(oldMode);
}

void MainWindow::sortDataByColumn(int column, Qt::SortOrder order)
{
    m_journal.sortByColumn(column, order);
    refreshModel();
    m_table->horizontalHeader()->setSortIndicator(column, order);
}

void MainWindow::showStatusTemp(const QString &text)
{
    statusBar()->showMessage(text, 4000);
}

void MainWindow::resizeSectionToContents(int section)
{
    QHeaderView *header = m_table->horizontalHeader();
    int current = header->sectionSize(section);
    int optimal = header->sectionSizeHint(section);
    int minimal = 30;
    if (current > minimal + 5) {
        header->resizeSection(section, minimal);
    } else {
        header->resizeSection(section, optimal);
    }
}

void MainWindow::onRowsMoved(const QModelIndex &, int, int, const QModelIndex &, int)
{
    QVector<Student> newOrder;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        Student st;
        auto *surnameItem = m_model->item(row, 1);
        if (!surnameItem)
            continue;
        st.surname = surnameItem->text().trimmed();
        if (!GroupJournal::isNameValid(st.surname)) {
            showStatusTemp(tr("Недопустимая фамилия после перетаскивания."));
            refreshModel();
            return;
        }
        st.marks.resize(m_journal.subjectCount());
        for (int col = 2; col < m_model->columnCount(); ++col) {
            auto *cell = m_model->item(row, col);
            if (!cell)
                continue;
            const QString text = cell->text().trimmed();
            bool ok = false;
            int mark = text.toInt(&ok);
            st.marks[col - 1] = (ok && mark >= 2 && mark <= 5) ? mark : 0;
        }
        newOrder.append(st);
    }
    if (m_journal.setStudents(newOrder)) {
        refreshModel();
        setModified(true);
    } else {
        showStatusTemp(tr("Не удалось применить новый порядок."));
    }
}

QVector<GroupJournal> MainWindow::streamGroups() const
{
    QVector<GroupJournal> result;
    result.append(m_journal);
    for (const auto &g : m_streamExtra)
        result.append(g);
    return result;
}

QString MainWindow::streamSummary() const
{
    if (m_streamExtra.isEmpty())
        return QString();
    return tr("Поток: %1 групп").arg(m_streamExtra.size() + 1);
}

bool MainWindow::ensureNameValid(const QString &text, const QString &context, QModelIndex focusIdx)
{
    if (GroupJournal::isNameValid(text))
        return true;
    showStatusTemp(tr("%1: только кириллица, пробел, - . ', длина до 64.").arg(context));
    if (focusIdx.isValid()) {
        m_table->setCurrentIndex(focusIdx);
        m_table->edit(focusIdx);
        m_model->setData(focusIdx, QColor(Qt::red), Qt::BackgroundRole);
    }
    return false;
}

bool MainWindow::ensureTextValid(const QString &text, const QRegularExpression &re, const QString &context, QModelIndex focusIdx)
{
    const QString trimmed = text.trimmed();
    if (re.match(trimmed).hasMatch())
        return true;
    showStatusTemp(tr("%1: допустимы буквы/цифры, пробел, - . ', длина до 64.").arg(context));
    if (focusIdx.isValid()) {
        m_table->setCurrentIndex(focusIdx);
        m_table->edit(focusIdx);
        m_model->setData(focusIdx, QColor(Qt::red), Qt::BackgroundRole);
    }
    return false;
}

QString MainWindow::normalizeSurname(const QString &text) const
{
    QString res = text.trimmed();
    if (res.isEmpty())
        return res;
    res[0] = res[0].toUpper();
    return res;
}

void MainWindow::addGroupToStream()
{
    if (m_modified) {
        QMessageBox::information(this, tr("Предупреждение"),
                                 tr("Добавление группы сбросит несохранённые изменения текущей группы."));
    }
    if (!maybeSave())
        return;
    const QString file = chooseOpenFile();
    if (file.isEmpty())
        return;

    GroupJournal g;
    QString err;
    if (!Storage::loadJournal(g, file, err)) {
        QMessageBox::warning(this, tr("Ошибка"), err);
        return;
    }

    // если нет базовой группы — устанавливаем эту и обнуляем поток
    if (m_journal.subjectCount() == 0) {
        m_journal = g;
        m_currentFile = file;
        m_streamExtra.clear();
        m_streamRejected.clear();
        setModified(false);
        refreshModel();
        updateWindowTitle();
        showStatusTemp(tr("Установлена базовая группа %1. Теперь можно добавлять другие группы в поток.").arg(QFileInfo(file).fileName()));
        return;
    }

    const auto &base = m_journal;
    bool okSubs = (g.subjectCount() == base.subjectCount());
    if (okSubs) {
        for (int j = 0; j < g.subjectCount(); ++j) {
            if (g.subjects().at(j).name != base.subjects().at(j).name) {
                okSubs = false;
                break;
            }
        }
    }
    if (!okSubs) {
        m_streamRejected << QFileInfo(file).fileName();
        QMessageBox::warning(this, tr("Несовместимо"),
                             tr("Группа %1 не добавлена: предметы не совпадают с базовой группой.").arg(QFileInfo(file).fileName()));
        return;
    }

    m_streamExtra.append(g);
    refreshStreamTable();
    updateStatsPanel();
    updateWindowTitle();
    showStatusTemp(tr("Группа добавлена в поток. Всего групп в потоке: %1").arg(m_streamExtra.size() + 1));
}

void MainWindow::buildStreamFromFiles()
{
    if (!maybeSave())
        return;

    const QStringList files = QFileDialog::getOpenFileNames(this,
                                                            tr("Выбор файлов групп"),
                                                            QString(),
                                                            tr("Журнал (*.bin);;Все файлы (*.*)"));
    if (files.isEmpty())
        return;

    QVector<GroupJournal> accepted;
    QStringList rejected;
    QString err;

    // если текущая группа уже загружена, используем её как базу для потока
    if (m_journal.subjectCount() > 0)
        accepted.append(m_journal);

    for (const QString &path : files) {
        GroupJournal g;
        if (!Storage::loadJournal(g, path, err)) {
            rejected << QFileInfo(path).fileName();
            continue;
        }

        if (accepted.isEmpty()) {
            accepted.append(g);
            continue;
        }

        const auto &base = accepted.first();
        bool okSubs = (g.subjectCount() == base.subjectCount());
        if (okSubs) {
            for (int j = 0; j < g.subjectCount(); ++j) {
                if (g.subjects().at(j).name != base.subjects().at(j).name) {
                    okSubs = false;
                    break;
                }
            }
        }
        if (okSubs) {
            accepted.append(g);
        } else {
            rejected << QFileInfo(path).fileName();
        }
    }

    if (accepted.isEmpty()) {
        QMessageBox::warning(this, tr("Поток"), tr("Не удалось загрузить ни одной совместимой группы."));
        return;
    }

    m_journal = accepted.first();
    m_currentFile.clear();
    m_streamExtra = accepted.mid(1);
    m_streamRejected = rejected;
    setModified(false);
    refreshModel();
    updateWindowTitle();
    refreshStreamTable();
    updateStatsPanel();

    QString summary = tr("Поток собран: %1 групп").arg(accepted.size());
    if (!rejected.isEmpty())
        summary += tr(", отклонено: %1").arg(rejected.join(", "));
    showStatusTemp(summary);
}

void MainWindow::clearStream()
{
    if (QMessageBox::question(this, tr("Очистка потока"),
                              tr("Очистить поток? Останется только текущая группа."),
                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;
    m_streamExtra.clear();
    m_streamRejected.clear();
    refreshStreamTable();
    updateStatsPanel();
    showStatusTemp(tr("Поток очищен (остаётся текущая группа)."));
    updateWindowTitle();
}

void MainWindow::applyFilter()
{
    auto *filterEdit = findChild<QLineEdit *>(QStringLiteral("filterEdit"));
    if (!filterEdit)
        return;
    bool anyHidden = false;
    const int mode = m_filterMode ? m_filterMode->currentIndex() : -1;
    const QString pattern = filterEdit->text().trimmed();
    if (mode == 0) { // фамилия
        if (pattern.isEmpty()) {
            clearFilter();
            return;
        }
        for (int row = 0; row < m_model->rowCount(); ++row) {
            auto *cell = m_model->item(row, 1);
            const QString name = cell ? cell->text() : QString();
            bool pass = name.contains(pattern, Qt::CaseInsensitive);
            m_table->setRowHidden(row, !pass);
            anyHidden = anyHidden || !pass;
        }
        showStatusTemp(tr("Фильтр (фамилия): %1").arg(pattern));
    } else if (mode == 1) { // оценка
        int subj = m_filterSubject ? m_filterSubject->currentIndex() : 0;
        if (subj < 0 || subj >= m_journal.subjectCount())
            subj = 0;
        int threshold = m_filterMark ? m_filterMark->value() : 3;
        for (int row = 0; row < m_model->rowCount(); ++row) {
            auto *cell = m_model->item(row, subj + 2);
            bool ok = false;
            int mark = cell ? cell->text().toInt(&ok) : 0;
            bool pass = ok && mark >= threshold;
            m_table->setRowHidden(row, !pass);
            anyHidden = anyHidden || !pass;
        }
        showStatusTemp(tr("Фильтр (оценка ≥ %1) по %2").arg(threshold).arg(m_filterSubject ? m_filterSubject->currentText() : QString()));
    }
    updateFilterIndicator();
    if (m_actClearFilter)
        m_actClearFilter->setEnabled(anyHidden);
}

void MainWindow::clearFilter()
{
    for (int row = 0; row < m_model->rowCount(); ++row)
        m_table->setRowHidden(row, false);
    auto *filterEdit = findChild<QLineEdit *>(QStringLiteral("filterEdit"));
    if (filterEdit)
        filterEdit->clear();
    if (m_filterMode)
        m_filterMode->setCurrentIndex(0); // по умолчанию фамилия
    showStatusTemp(tr("Фильтр снят."));
    updateFilterIndicator();
    if (m_actClearFilter)
        m_actClearFilter->setEnabled(false);
}

bool MainWindow::maybeSave()
{
    if (!m_modified)
        return true;
    auto res = QMessageBox::warning(this, tr("Журнал успеваемости"),
                                    tr("Данные были изменены.\nСохранить изменения?"),
                                    QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
    if (res == QMessageBox::Yes) {
        saveFile();
        return !m_modified;
    }
    if (res == QMessageBox::No)
        return true;
    return false;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

void MainWindow::setModified(bool modified)
{
    m_modified = modified;
    if (m_actSave)
        m_actSave->setEnabled(m_modified || !m_currentFile.isEmpty());
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    QString title = tr("Журнал успеваемости");
    if (!m_journal.groupName().isEmpty())
        title += QStringLiteral(" — %1").arg(m_journal.groupName());
    if (!m_currentFile.isEmpty())
        title += QStringLiteral(" [%1]").arg(m_currentFile);
    if (!streamSummary().isEmpty())
        title += QStringLiteral(" (%1)").arg(streamSummary());
    if (m_modified)
        title += QStringLiteral(" *");
    setWindowTitle(title);
}
void MainWindow::updateStatsPanel()
{
    auto *statsText = findChild<QPlainTextEdit *>(QStringLiteral("statsText"));
    if (!statsText)
        return;
    const int tabIndex = m_tabs ? m_tabs->currentIndex() : 0;
    QStringList lines;

    if (tabIndex == 1 && streamGroups().size() > 1) {
        auto groups = streamGroups();
        int totalStudents = 0;
        for (const auto &g : groups)
            totalStudents += g.studentCount();

        lines << tr("Поток: %1 групп").arg(groups.size());
        lines << tr("Студентов всего: %1").arg(totalStudents);
        lines << tr("Предметов: %1").arg(groups.first().subjectCount());
        lines << tr("Средний балл (поток): %1").arg(Statistics::averageAllStream(groups), 0, 'f', 2);
        for (int i = 0; i < groups.first().subjectCount(); ++i) {
            lines << QStringLiteral("%1 (поток): %2")
                         .arg(groups.first().subjects().at(i).name)
                         .arg(Statistics::averageBySubjectStream(groups, i), 0, 'f', 2);
        }
    } else {
        lines << tr("Группа: %1").arg(m_journal.groupName().isEmpty() ? tr("не задана") : m_journal.groupName());
        lines << tr("Студентов: %1").arg(m_journal.studentCount());
        lines << tr("Предметов: %1").arg(m_journal.subjectCount());
        lines << tr("Средний балл: %1").arg(m_journal.averageAll(), 0, 'f', 2);
        for (int i = 0; i < m_journal.subjectCount(); ++i) {
            lines << QStringLiteral("%1: %2")
                         .arg(m_journal.subjects().at(i).name)
                         .arg(m_journal.averageBySubject(i), 0, 'f', 2);
        }
    }

    statsText->setPlainText(lines.join("\n"));
}

void MainWindow::updateFilterIndicator()
{
    if (!m_filterIndicator)
        return;
    bool anyHidden = false;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_table->isRowHidden(row)) {
            anyHidden = true;
            break;
        }
    }
    if (anyHidden) {
        QString mode = m_filterMode ? m_filterMode->currentText() : tr("Фильтр");
        m_filterIndicator->setText(tr("%1 активен").arg(mode));
        m_filterIndicator->setStyleSheet(QStringLiteral("color: orange; font-weight: bold;"));
    } else {
        m_filterIndicator->setText(tr("Фильтр: нет"));
        m_filterIndicator->setStyleSheet(QString());
    }
}
