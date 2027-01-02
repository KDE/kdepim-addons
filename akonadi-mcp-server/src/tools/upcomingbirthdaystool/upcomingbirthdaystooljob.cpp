/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "upcomingbirthdaystooljob.h"
#include <Akonadi/ItemFetchScope>
#include <Akonadi/RecursiveItemFetchJob>
#include <KContacts/Addressee>
#include <KJob>
#include <KLocalizedString>
#include <QDate>
#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace
{
struct UpcomingBirthday {
    QDate date;
    QString entry;
};

[[nodiscard]] QDate birthdayInYear(QDate birthday, int year)
{
    QDate date(year, birthday.month(), birthday.day());
    if (!date.isValid()) {
        // February 29 on a non-leap year
        date = QDate(year, 2, 28);
    }
    return date;
}
}

UpcomingBirthdaysToolJob::UpcomingBirthdaysToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

UpcomingBirthdaysToolJob::~UpcomingBirthdaysToolJob() = default;

void UpcomingBirthdaysToolJob::setDays(int days)
{
    mDays = days;
}

bool UpcomingBirthdaysToolJob::canStart() const
{
    return ToolJobBase::canStart() && mDays > 0;
}

QString UpcomingBirthdaysToolJob::invalidArgumentsMessage() const
{
    return i18n("Number of days must be a positive integer");
}

void UpcomingBirthdaysToolJob::startJob()
{
    auto fetchJob = new Akonadi::RecursiveItemFetchJob(Akonadi::Collection::root(), {KContacts::Addressee::mimeType()}, this);
    fetchJob->fetchScope().fetchFullPayload();
    connect(fetchJob, &KJob::result, this, &UpcomingBirthdaysToolJob::slotResult);
    setCurrentJob(fetchJob);
    fetchJob->start();
}

void UpcomingBirthdaysToolJob::slotResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact fetch failed: %1"))) {
        return;
    }
    const QDate today = QDate::currentDate();
    const QDate lastDay = today.addDays(mDays);
    const Akonadi::Item::List items = qobject_cast<Akonadi::RecursiveItemFetchJob *>(job)->items();
    QList<UpcomingBirthday> birthdays;
    for (const Akonadi::Item &item : items) {
        if (!item.hasPayload<KContacts::Addressee>()) {
            continue;
        }
        const auto contact = item.payload<KContacts::Addressee>();
        const QDate birthday = contact.birthday().date();
        if (!birthday.isValid()) {
            continue;
        }
        QDate nextBirthday = birthdayInYear(birthday, today.year());
        if (nextBirthday < today) {
            nextBirthday = birthdayInYear(birthday, today.year() + 1);
        }
        if (nextBirthday > lastDay) {
            continue;
        }
        QString name = contact.realName();
        if (name.isEmpty()) {
            name = contact.preferredEmail();
        }
        QString entry = u"%1: %2"_s.arg(nextBirthday.toString(Qt::ISODate), name);
        if (birthday.year() > 0) {
            entry += u" (turns %1)"_s.arg(nextBirthday.year() - birthday.year());
        }
        birthdays.append({nextBirthday, entry});
    }
    if (birthdays.isEmpty()) {
        finish(i18np("No birthday in the next day", "No birthday in the next %1 days", mDays));
        return;
    }
    std::ranges::sort(birthdays, {}, &UpcomingBirthday::date);
    QStringList entries;
    entries.reserve(birthdays.count());
    for (const UpcomingBirthday &birthday : std::as_const(birthdays)) {
        entries.append(birthday.entry);
    }
    finish(entries.join(u'\n'));
}

#include "moc_upcomingbirthdaystooljob.cpp"
