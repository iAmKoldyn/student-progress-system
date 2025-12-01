#include "storage.h"

#include <QDataStream>
#include <QFile>
#include <QObject>
#include <QTextStream>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace
{
constexpr qint32 kFormatVersion = 3;
// Используем совместимый формат Qt 5.15 для сериализации, чтобы файлы одинаково читались в Qt5/Qt6.
constexpr QDataStream::Version kStreamVersion = QDataStream::Qt_5_15;
}

namespace Storage
{

bool saveJournal(const GroupJournal &journal, const QString &fileName, QString &error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QObject::tr("Не удалось открыть файл для записи: %1").arg(file.errorString());
        return false;
    }

    bool ok = false;
    try {
        QDataStream out(&file);
        out.setVersion(kStreamVersion);

        out << kFormatVersion;
        out << journal.groupName();

        const qint32 subjectsCount = journal.subjectCount();
        const qint32 studentsCount = journal.studentCount();

        out << subjectsCount;
        out << studentsCount;

        for (const auto &sub : journal.subjects())
            out << sub.name;

        for (const auto &st : journal.students()) {
            out << st.id;
            out << st.surname;
            for (int mark : st.marks)
                out << qint32(mark);
        }

        ok = (out.status() == QDataStream::Ok);
    } catch (...) {
        ok = false;
    }

    if (!ok) {
        error = QObject::tr("Ошибка записи в поток.");
        file.remove();
    }
    return ok;
}

bool loadJournal(GroupJournal &journal, const QString &fileName, QString &error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QObject::tr("Не удалось открыть файл для чтения: %1").arg(file.errorString());
        return false;
    }

    QDataStream in(&file);
    in.setVersion(kStreamVersion);

    qint32 version = 0;
    in >> version;
    if (version < 1 || version > kFormatVersion) {
        error = QObject::tr("Неподдерживаемая версия файла.");
        return false;
    }

    QString groupName;
    qint32 subjectsCount = 0;
    qint32 studentsCount = 0;

    in >> groupName;
    in >> subjectsCount;
    in >> studentsCount;

    if (subjectsCount < 0 || subjectsCount > GroupJournal::kMaxSubjects ||
        studentsCount < 0 || studentsCount > GroupJournal::kMaxStudents) {
        error = QObject::tr("Файл повреждён или содержит неверные размеры.");
        return false;
    }

    QVector<Subject> subjects;
    subjects.reserve(subjectsCount);
    for (int i = 0; i < subjectsCount; ++i) {
        Subject s;
        in >> s.name;
        subjects.append(s);
    }

    QVector<Student> students;
    students.reserve(studentsCount);
    for (int i = 0; i < studentsCount; ++i) {
        Student st;
        if (version >= 3) {
            in >> st.id;
        } else if (version == 2) {
            qint64 numericId = 0;
            in >> numericId;
            st.id = QString::number(numericId);
        } else {
            st.id.clear();
        }
        in >> st.surname;
        st.marks.resize(subjectsCount);
        for (int j = 0; j < subjectsCount; ++j) {
            qint32 mark = 0;
            in >> mark;
            if (mark == 0 || (mark >= 2 && mark <= 5))
                st.marks[j] = mark;
            else
                st.marks[j] = 0;
        }
        students.append(st);
    }

    if (in.status() != QDataStream::Ok) {
        error = QObject::tr("Ошибка чтения потока или повреждённый файл.");
        return false;
    }

    journal.clear();
    journal.setGroupName(groupName);
    journal.setSubjects(subjects);
    if (!journal.setStudents(students)) {
        error = QObject::tr("Некорректные данные в файле.");
        return false;
    }
    return true;
}

bool saveStream(const QVector<GroupJournal> &groups, const QString &fileName, QString &error)
{
    if (groups.isEmpty()) {
        error = QObject::tr("Нет данных для сохранения потока.");
        return false;
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QObject::tr("Не удалось открыть файл для записи: %1").arg(file.errorString());
        return false;
    }
    QDataStream out(&file);
    out.setVersion(kStreamVersion);
    out << kFormatVersion;
    qint32 groupCount = groups.size();
    out << groupCount;
    for (const auto &journal : groups) {
        out << journal.groupName();
        const qint32 subjectsCount = journal.subjectCount();
        const qint32 studentsCount = journal.studentCount();
        out << subjectsCount;
        out << studentsCount;
        for (const auto &sub : journal.subjects())
            out << sub.name;
        for (const auto &st : journal.students()) {
            out << st.id;
            out << st.surname;
            for (int mark : st.marks)
                out << qint32(mark);
        }
    }
    if (out.status() != QDataStream::Ok) {
        error = QObject::tr("Ошибка записи потока.");
        return false;
    }
    return true;
}

bool loadStream(QVector<GroupJournal> &groups, const QString &fileName, QString &error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QObject::tr("Не удалось открыть файл потока: %1").arg(file.errorString());
        return false;
    }
    QDataStream in(&file);
    in.setVersion(kStreamVersion);
    qint32 version = 0;
    in >> version;
    if (version < 1 || version > kFormatVersion) {
        error = QObject::tr("Неподдерживаемая версия файла потока.");
        return false;
    }
    qint32 groupCount = 0;
    in >> groupCount;
    if (groupCount <= 0 || groupCount > 1000) {
        error = QObject::tr("Некорректное количество групп в потоке.");
        return false;
    }
    QVector<GroupJournal> result;
    result.reserve(groupCount);
    for (int g = 0; g < groupCount; ++g) {
        QString groupName;
        qint32 subjectsCount = 0;
        qint32 studentsCount = 0;
        in >> groupName;
        in >> subjectsCount;
        in >> studentsCount;
        if (subjectsCount < 0 || subjectsCount > GroupJournal::kMaxSubjects ||
            studentsCount < 0 || studentsCount > GroupJournal::kMaxStudents) {
            error = QObject::tr("Повреждённые данные группы в потоке.");
            return false;
        }
        QVector<Subject> subjects;
        subjects.reserve(subjectsCount);
        for (int i = 0; i < subjectsCount; ++i) {
            Subject s;
            in >> s.name;
            subjects.append(s);
        }
        QVector<Student> students;
        students.reserve(studentsCount);
        for (int i = 0; i < studentsCount; ++i) {
            Student st;
            if (version >= 3) {
                in >> st.id;
            } else if (version == 2) {
                qint64 numericId = 0;
                in >> numericId;
                st.id = QString::number(numericId);
            } else {
                st.id.clear();
            }
            in >> st.surname;
            st.marks.resize(subjectsCount);
            for (int j = 0; j < subjectsCount; ++j) {
                qint32 mark = 0;
                in >> mark;
                st.marks[j] = (mark == 0 || (mark >= 2 && mark <= 5)) ? mark : 0;
            }
            students.append(st);
        }
        if (in.status() != QDataStream::Ok) {
            error = QObject::tr("Ошибка чтения потока.");
            return false;
        }
        GroupJournal journal;
        journal.setGroupName(groupName);
        journal.setSubjects(subjects);
        if (!journal.setStudents(students)) {
            error = QObject::tr("Не удалось собрать группу из потока.");
            return false;
        }
        result.append(journal);
    }
    groups = result;
    return true;
}

bool saveReportTxt(const GroupJournal &journal, const QVector<GroupJournal> &streamGroups, const QStringList &rejected, const QString &fileName, QString &error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        error = QObject::tr("Не удалось открыть файл для отчёта: %1").arg(file.errorString());
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    out << QObject::tr("Отчёт по успеваемости группы: %1\n\n").arg(journal.groupName());
    out << QObject::tr("Предметы:") << "\n";
    for (int i = 0; i < journal.subjectCount(); ++i)
        out << "  " << i + 1 << ". " << journal.subjects().at(i).name << "\n";

    out << "\n" << QObject::tr("Студенты и оценки:") << "\n";
    int nameWidth = 0;
    for (const auto &st : journal.students())
        nameWidth = qMax(nameWidth, st.surname.size());
    nameWidth = qMax(nameWidth, 8);

    out << QObject::tr("Фамилия").leftJustified(nameWidth + 2);
    for (const auto &sub : journal.subjects())
        out << sub.name.leftJustified(6);
    out << "\n";

    for (const auto &st : journal.students()) {
        out << st.surname.leftJustified(nameWidth + 2);
        for (int m : st.marks)
            out << (m == 0 ? QStringLiteral("-") : QString::number(m)).leftJustified(6);
        out << "\n";
    }

    out << "\n" << QObject::tr("Средние баллы по предметам:") << "\n";
    for (int i = 0; i < journal.subjectCount(); ++i) {
        out << "  " << journal.subjects().at(i).name << ": " << QString::number(journal.averageBySubject(i), 'f', 2) << "\n";
    }

    out << "\n" << QObject::tr("Средний балл по всем экзаменам: ") << QString::number(journal.averageAll(), 'f', 2) << "\n";
    if (streamGroups.size() > 1) {
        out << "\n" << QObject::tr("Поток (всего групп: %1)").arg(streamGroups.size()) << "\n";
        for (int i = 0; i < journal.subjectCount(); ++i) {
            out << "  " << journal.subjects().at(i).name << ": "
                << QString::number(Statistics::averageBySubjectStream(streamGroups, i), 'f', 2) << "\n";
        }
        out << QObject::tr("Средний балл по всем экзаменам (поток): ")
            << QString::number(Statistics::averageAllStream(streamGroups), 'f', 2) << "\n";
        out << QObject::tr("Процент успеваемости по предметам:") << "\n";
        for (int i = 0; i < journal.subjectCount(); ++i) {
            int pass = 0, total = 0;
            for (const auto &g : streamGroups) {
                for (const auto &st : g.students()) {
                    int mark = st.marks.value(i, 0);
                    if (mark > 0) {
                        ++total;
                        if (mark >= 3)
                            ++pass;
                    }
                }
            }
            out << "  " << journal.subjects().at(i).name << ": "
                << QString::number(total == 0 ? 0.0 : (100.0 * pass / total), 'f', 2) << "%\n";
        }
        if (!rejected.isEmpty()) {
            out << QObject::tr("Исключены из потока (несовместимые предметы): ") << rejected.join(", ") << "\n";
        }
    }

    if (out.status() != QTextStream::Ok) {
        error = QObject::tr("Ошибка записи отчёта.");
        return false;
    }
    return true;
}

bool saveStreamReportTxt(const QVector<GroupJournal> &streamGroups, const QStringList &rejected, const QString &fileName, QString &error)
{
    if (streamGroups.size() < 2) {
        error = QObject::tr("Недостаточно групп для потока.");
        return false;
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        error = QObject::tr("Не удалось открыть файл для отчёта: %1").arg(file.errorString());
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    const GroupJournal &base = streamGroups.first();
    out << QObject::tr("Отчёт по потоку (всего групп: %1)\n\n").arg(streamGroups.size());
    out << QObject::tr("Предметы:") << "\n";
    for (int i = 0; i < base.subjectCount(); ++i)
        out << "  " << i + 1 << ". " << base.subjects().at(i).name << "\n";

    out << "\n" << QObject::tr("Средние баллы по предметам (по каждой группе):") << "\n";
    for (int i = 0; i < base.subjectCount(); ++i) {
        out << base.subjects().at(i).name << ":\n";
        for (const auto &g : streamGroups) {
            out << "  " << g.groupName() << ": "
                << QString::number(g.averageBySubject(i), 'f', 2) << "\n";
        }
        out << "  " << QObject::tr("Поток") << ": "
            << QString::number(Statistics::averageBySubjectStream(streamGroups, i), 'f', 2) << "\n";
    }

    out << "\n" << QObject::tr("Средний балл по всем экзаменам:") << "\n";
    for (const auto &g : streamGroups) {
        out << "  " << g.groupName() << ": "
            << QString::number(g.averageAll(), 'f', 2) << "\n";
    }
    out << "  " << QObject::tr("Поток") << ": "
        << QString::number(Statistics::averageAllStream(streamGroups), 'f', 2) << "\n";

    out << "\n" << QObject::tr("Доля сдавших (>=3) по предметам, %:") << "\n";
    for (int i = 0; i < base.subjectCount(); ++i) {
        int pass = 0, total = 0;
        for (const auto &g : streamGroups) {
            for (const auto &st : g.students()) {
                int mark = st.marks.value(i, 0);
                if (mark > 0) {
                    ++total;
                    if (mark >= 3)
                        ++pass;
                }
            }
        }
        out << "  " << base.subjects().at(i).name << ": "
            << QString::number(total == 0 ? 0.0 : (100.0 * pass / total), 'f', 2) << "%\n";
    }

    if (!rejected.isEmpty()) {
        out << "\n" << QObject::tr("Исключены из потока (несовместимые предметы): ") << rejected.join(", ") << "\n";
    }

    if (out.status() != QTextStream::Ok) {
        error = QObject::tr("Ошибка записи отчёта.");
        return false;
    }
    return true;
}

} // namespace Storage
