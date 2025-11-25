#pragma once

#include "journal.h"
#include "statistics.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace Storage
{
bool saveJournal(const GroupJournal &journal, const QString &fileName, QString &error);
bool loadJournal(GroupJournal &journal, const QString &fileName, QString &error);
bool saveReportTxt(const GroupJournal &journal, const QVector<GroupJournal> &streamGroups, const QStringList &rejected, const QString &fileName, QString &error);
bool saveStreamReportTxt(const QVector<GroupJournal> &streamGroups, const QStringList &rejected, const QString &fileName, QString &error);
bool saveStream(const QVector<GroupJournal> &groups, const QString &fileName, QString &error);
bool loadStream(QVector<GroupJournal> &groups, const QString &fileName, QString &error);
}
