#pragma once

#include "journal.h"

namespace Statistics
{
double averageBySubjectStream(const QVector<GroupJournal> &groups, int subjectIndex);
double averageAllStream(const QVector<GroupJournal> &groups);
}
