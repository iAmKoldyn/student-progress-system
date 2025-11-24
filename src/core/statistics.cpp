#include "statistics.h"

namespace Statistics
{

double averageBySubjectStream(const QVector<GroupJournal> &groups, int subjectIndex)
{
    int sum = 0;
    int count = 0;
    for (const auto &g : groups) {
        if (subjectIndex < 0 || subjectIndex >= g.subjectCount())
            continue;
        for (const auto &st : g.students()) {
            int mark = st.marks.value(subjectIndex, 0);
            if (mark > 0) {
                sum += mark;
                ++count;
            }
        }
    }
    return count == 0 ? 0.0 : static_cast<double>(sum) / count;
}

double averageAllStream(const QVector<GroupJournal> &groups)
{
    int sum = 0;
    int count = 0;
    for (const auto &g : groups) {
        for (const auto &st : g.students()) {
            for (int mark : st.marks) {
                if (mark > 0) {
                    sum += mark;
                    ++count;
                }
            }
        }
    }
    return count == 0 ? 0.0 : static_cast<double>(sum) / count;
}

} // namespace Statistics
