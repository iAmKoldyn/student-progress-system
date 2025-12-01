#pragma once

#include <QString>
#include <QVector>
#include <Qt>

struct Subject
{
    QString name;
};

struct Student
{
    QString id;
    QString surname;
    QVector<int> marks; // 0 означает отсутствующую оценку
};

class GroupJournal
{
public:
    static constexpr int kMaxStudents = 25;
    static constexpr int kMaxSubjects = 10;

    void clear();

    int subjectCount() const { return m_subjects.size(); }
    int studentCount() const { return m_students.size(); }

    const QVector<Subject> &subjects() const { return m_subjects; }
    const QVector<Student> &students() const { return m_students; }

    void setGroupName(const QString &name) { m_groupName = name; }
    const QString &groupName() const { return m_groupName; }

    void setSubjects(const QVector<Subject> &subjects);
    bool setStudents(const QVector<Student> &students);
    bool addStudentSorted(const QString &surname);
    bool insertStudent(int row, const QString &surname);
    bool removeStudent(int row);
    void sortBySurname();
    void sortByColumn(int column, Qt::SortOrder order);
    void restoreOrder();
    void ensureMarksSize();
    void invalidateSavedOrder() { m_savedOrder.clear(); }
    static bool isNameValid(const QString &text, int maxLen = 64);

    bool setMark(int studentRow, int subjectCol, int mark);
    bool setSurname(int studentRow, const QString &surname);

    double averageBySubject(int subjectIndex) const;
    double averageByStudent(int studentIndex) const;
    double averageAll() const;

private:
    QString generateId() const;
    QString m_groupName;
    QVector<Subject> m_subjects;
    QVector<Student> m_students;
    QVector<Student> m_savedOrder;
};
