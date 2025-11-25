#include "storage.h"
#include "journal.h"

#include <QString>
#include <QVector>
#include <QDir>
#include <iostream>

GroupJournal makeGroup(const QString &name, const QVector<Subject> &subjects, const QVector<QPair<QString, QVector<int>>> &studData)
{
    GroupJournal g;
    g.setGroupName(name);
    g.setSubjects(subjects);
    QVector<Student> studs;
    studs.reserve(studData.size());
    for (const auto &p : studData) {
        Student s;
        s.id = 0; // будет назначен при setStudents
        s.surname = p.first;
        s.marks = p.second;
        studs.push_back(s);
    }
    g.setStudents(studs);
    return g;
}

int main()
{
    QVector<Subject> subjects = {{"Матанализ"}, {"Линейная алгебра"}, {"Программирование"}};

    GroupJournal groupA = makeGroup(
        "ИВТ-21А",
        subjects,
        {
            {"Абрамов", {5, 4, 5}},
            {"Беляев", {3, 2, 4}},
            {"Васильев", {4, 3, 4}},
            {"Громов", {2, 3, 0}},
            {"Денисова", {5, 5, 5}},
            {"Ершов", {3, 3, 3}},
            {"Жуков", {4, 4, 2}},
            {"Зайцева", {5, 4, 4}},
            {"Иванов", {2, 2, 2}},
            {"Кузнецов", {4, 5, 4}},
            {"Ларионова", {5, 3, 5}},
            {"Морозов", {3, 4, 3}},
        });

    GroupJournal groupB = makeGroup(
        "ИВТ-21Б",
        subjects,
        {
            {"Агапов", {4, 4, 4}},
            {"Борисова", {5, 5, 4}},
            {"Власов", {3, 3, 2}},
            {"Гордеев", {2, 3, 3}},
            {"Дьякова", {5, 4, 5}},
            {"Егорова", {4, 2, 4}},
            {"Журавлёв", {3, 4, 3}},
            {"Зайцев", {5, 5, 5}},
            {"Исаев", {2, 2, 3}},
            {"Ким", {4, 3, 4}},
        });

    QDir().mkpath("test_data");
    QString err;
    if (!Storage::saveJournal(groupA, "test_data/group_A.bin", err)) {
        std::cerr << "Ошибка сохранения group_A: " << err.toStdString() << std::endl;
        return 1;
    }
    if (!Storage::saveJournal(groupB, "test_data/group_B.bin", err)) {
        std::cerr << "Ошибка сохранения group_B: " << err.toStdString() << std::endl;
        return 1;
    }

    QVector<GroupJournal> stream = {groupA, groupB};
    if (!Storage::saveStream(stream, "test_data/group_stream.flow", err)) {
        std::cerr << "Ошибка сохранения потока: " << err.toStdString() << std::endl;
        return 1;
    }

    std::cout << "Файлы записаны в каталог test_data\n";
    return 0;
}
