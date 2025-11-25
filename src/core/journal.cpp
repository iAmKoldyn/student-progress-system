#include "journal.h"

#include <algorithm>
#include <Qt>
#include <QRegularExpression>
#include <QUuid>

void GroupJournal::clear()
{
    m_groupName.clear();
    m_subjects.clear();
    m_students.clear();
    m_savedOrder.clear();
}

void GroupJournal::setSubjects(const QVector<Subject> &subjects)
{
    if (subjects.size() > kMaxSubjects)
        return;
    m_subjects = subjects;
    invalidateSavedOrder();
    ensureMarksSize();
}

bool GroupJournal::setStudents(const QVector<Student> &students)
{
    if (students.size() > kMaxStudents)
        return false;
    for (const auto &st : students) {
        if (st.marks.size() > kMaxSubjects)
            return false;
    }
    m_students = students;
    invalidateSavedOrder();
    ensureMarksSize();
    for (auto &st : m_students) {
        if (st.id.isEmpty())
            st.id = generateId();
    }
    return true;
}

bool GroupJournal::addStudentSorted(const QString &surname)
{
    if (m_students.size() >= kMaxStudents)
        return false;
    if (!isNameValid(surname))
        return false;
    Student st;
    st.surname = surname;
    st.marks = QVector<int>(m_subjects.size(), 0);
    st.id = generateId();

    auto it = std::lower_bound(m_students.begin(), m_students.end(), surname,
                               [](const Student &s, const QString &v) { return s.surname.localeAwareCompare(v) < 0; });
    m_students.insert(it, st);
    invalidateSavedOrder();
    return true;
}

bool GroupJournal::removeStudent(int row)
{
    if (row < 0 || row >= m_students.size())
        return false;
    m_students.removeAt(row);
    invalidateSavedOrder();
    return true;
}

bool GroupJournal::insertStudent(int row, const QString &surname)
{
    if (m_students.size() >= kMaxStudents)
        return false;
    if (row < 0)
        row = 0;
    if (row > m_students.size())
        row = m_students.size();
    Student st;
    if (!isNameValid(surname))
        return false;
    st.surname = surname.trimmed();
    st.marks = QVector<int>(m_subjects.size(), 0);
    st.id = generateId();
    m_students.insert(row, st);
    invalidateSavedOrder();
    return true;
}

void GroupJournal::sortBySurname()
{
    std::sort(m_students.begin(), m_students.end(), [](const Student &a, const Student &b) {
        return a.surname.localeAwareCompare(b.surname) < 0;
    });
}

void GroupJournal::sortByColumn(int column, Qt::SortOrder order)
{
    if (m_savedOrder.isEmpty())
        m_savedOrder = m_students;
    // column: 1 = surname, 2+ = subjects (offset 2)
    if (column <= 1) {
        sortBySurname();
        if (order == Qt::DescendingOrder)
            std::reverse(m_students.begin(), m_students.end());
        return;
    }
    const int subj = column - 2;
    if (subj < 0 || subj >= m_subjects.size())
        return;
    std::sort(m_students.begin(), m_students.end(), [order, subj](const Student &a, const Student &b) {
        int ma = a.marks.value(subj, 0);
        int mb = b.marks.value(subj, 0);
        if (ma == mb)
            return order == Qt::AscendingOrder ? a.surname.localeAwareCompare(b.surname) < 0
                                               : a.surname.localeAwareCompare(b.surname) > 0;
        return order == Qt::AscendingOrder ? ma < mb : ma > mb;
    });
}

void GroupJournal::restoreOrder()
{
    if (m_savedOrder.isEmpty())
        return;
    m_students = m_savedOrder;
    m_savedOrder.clear();
}

void GroupJournal::ensureMarksSize()
{
    for (auto &st : m_students) {
        st.marks.resize(m_subjects.size());
    }
}

QString GroupJournal::generateId() const
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

bool GroupJournal::setMark(int studentRow, int subjectCol, int mark)
{
    if (studentRow < 0 || studentRow >= m_students.size())
        return false;
    if (subjectCol < 0 || subjectCol >= m_subjects.size())
        return false;
    if (mark != 0 && (mark < 2 || mark > 5))
        return false;
    m_students[studentRow].marks[subjectCol] = mark;
    // изменение данных обнуляет сохранённый порядок
    invalidateSavedOrder();
    return true;
}

bool GroupJournal::setSurname(int studentRow, const QString &surname)
{
    if (studentRow < 0 || studentRow >= m_students.size())
        return false;
    m_students[studentRow].surname = surname;
    invalidateSavedOrder();
    return true;
}

double GroupJournal::averageBySubject(int subjectIndex) const
{
    if (subjectIndex < 0 || subjectIndex >= m_subjects.size())
        return 0.0;
    int sum = 0;
    int count = 0;
    for (const auto &st : m_students) {
        int mark = st.marks.value(subjectIndex, 0);
        if (mark > 0) {
            sum += mark;
            ++count;
        }
    }
    return count == 0 ? 0.0 : static_cast<double>(sum) / count;
}

double GroupJournal::averageByStudent(int studentIndex) const
{
    if (studentIndex < 0 || studentIndex >= m_students.size())
        return 0.0;
    int sum = 0;
    int count = 0;
    for (int mark : m_students[studentIndex].marks) {
        if (mark > 0) {
            sum += mark;
            ++count;
        }
    }
    return count == 0 ? 0.0 : static_cast<double>(sum) / count;
}

double GroupJournal::averageAll() const
{
    int sum = 0;
    int count = 0;
    for (const auto &st : m_students) {
        for (int mark : st.marks) {
            if (mark > 0) {
                sum += mark;
                ++count;
            }
        }
    }
    return count == 0 ? 0.0 : static_cast<double>(sum) / count;
}

bool GroupJournal::isNameValid(const QString &text, int maxLen)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > maxLen)
        return false;
    static const QRegularExpression re(QStringLiteral("^[А-Яа-яЁё\\s\\-\\.']+$"));
    return re.match(trimmed).hasMatch();
}
