/*
  SPDX-FileCopyrightText: 2016 Klarälvdalens Datakonsult AB, a KDAB Group company <info@kdab.net>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "pgpkeymemento.h"

#include <KLocalizedString>
#include <QGpgME/KeyListJob>
#include <QGpgME/Protocol>
#include <gpgme++/keylistresult.h>
#include <gpgme.h>

PgpKeyMemento::PgpKeyMemento()
    : QObject(nullptr)
    , MimeTreeParser::Interface::BodyPartMemento()
{
}

PgpKeyMemento::~PgpKeyMemento()
{
    cancelJob();
}

void PgpKeyMemento::detach()
{
    disconnect(this, SIGNAL(update(MimeTreeParser::UpdateMode)), nullptr, nullptr);
    cancelJob();
}

void PgpKeyMemento::cancelJob()
{
    if (mJob) {
        mJob->disconnect(this);
        mJob->slotCancel();
        mJob = nullptr;
    }
}

void PgpKeyMemento::notify()
{
    Q_EMIT update(MimeTreeParser::Force);
}

bool PgpKeyMemento::isRunning() const
{
    return !mJob.isNull();
}

GpgME::Key PgpKeyMemento::key() const
{
    return mKey;
}

QString PgpKeyMemento::error() const
{
    return mError;
}

std::unique_ptr<QGpgME::KeyListJob> PgpKeyMemento::createJob()
{
    cancelJob();
    mKey = GpgME::Key();
    mError.clear();
    const auto proto = QGpgME::openpgp();
    std::unique_ptr<QGpgME::KeyListJob> job(proto ? proto->keyListJob(false, false, true) : nullptr);
    if (!job) {
        mError = i18n("Could not start the OpenPGP key lookup.");
    }
    return job;
}

bool PgpKeyMemento::start(const QString &fingerprint)
{
    auto job = createJob();
    if (!job) {
        return false;
    }
    connect(job.get(), &QGpgME::KeyListJob::nextKey, this, &PgpKeyMemento::onKeyReceived);
    connect(job.get(), &QGpgME::KeyListJob::result, this, &PgpKeyMemento::onListJobFinished);
    if (const auto err = job->start({fingerprint})) {
        mError = QString::fromStdString(err.asStdString());
        return false;
    }

    mJob = job.release();
    return true;
}

void PgpKeyMemento::exec(const QString &fingerprint)
{
    const auto job = createJob();
    if (!job) {
        return;
    }
    std::vector<GpgME::Key> outKeys;
    auto result = job->exec({fingerprint}, false, outKeys);
    if (result.error()) {
        mError = QString::fromStdString(result.error().asStdString());
    } else if (!outKeys.empty()) {
        mKey = outKeys[0];
    }
}

void PgpKeyMemento::onKeyReceived(const GpgME::Key &key)
{
    mKey = key;
}

void PgpKeyMemento::onListJobFinished(const GpgME::KeyListResult &result)
{
    mJob = nullptr;
    if (result.error()) {
        mError = QString::fromStdString(result.error().asStdString());
    }

    notify();
}

#include "moc_pgpkeymemento.cpp"
