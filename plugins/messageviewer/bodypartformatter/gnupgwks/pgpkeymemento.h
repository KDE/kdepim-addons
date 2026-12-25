/*
  SPDX-FileCopyrightText: 2016 Klarälvdalens Datakonsult AB, a KDAB Group company <info@kdab.net>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include <MimeTreeParser/BodyPart>
#include <MimeTreeParser/Enums>
#include <QObject>
#include <QPointer>

#include <gpgme++/key.h>

#include <memory>

namespace GpgME
{
class KeyListResult;
}

namespace QGpgME
{
class KeyListJob;
}

class PgpKeyMemento : public QObject, public MimeTreeParser::Interface::BodyPartMemento
{
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning)
public:
    PgpKeyMemento();
    ~PgpKeyMemento() override;

    [[nodiscard]] bool isRunning() const;

    [[nodiscard]] GpgME::Key key() const;
    [[nodiscard]] QString error() const;

    [[nodiscard]] bool start(const QString &fingerprint);
    void exec(const QString &fingerprint);

    void detach() override;

Q_SIGNALS:
    void update(MimeTreeParser::UpdateMode update);

private:
    void notify();
    void cancelJob();
    [[nodiscard]] std::unique_ptr<QGpgME::KeyListJob> createJob();

private:
    void onKeyReceived(const GpgME::Key &key);
    void onListJobFinished(const GpgME::KeyListResult &result);

    QPointer<QGpgME::KeyListJob> mJob;
    GpgME::Key mKey;
    QString mError;

    friend class PgpKeyMementoTest;
};
