/*
  SPDX-FileCopyrightText: 2026 Till Adam <adam@kde.org>

  SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "../gnupgwks/pgpkeymemento.h"

#include <QGpgME/KeyListJob>
#include <QList>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>
#include <gpgme++/global.h>

using namespace Qt::Literals::StringLiterals;

class PgpKeyMementoTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        GpgME::initializeLibrary();
    }

    void testDestroyWhileRunning()
    {
        // Destroying PgpKeyMemento while its QGpgME::KeyListJob worker thread is still
        // running must cancel the job asynchronously rather than deleting the QThread
        // synchronously as a QObject child.
        QList<QPointer<QGpgME::KeyListJob>> jobs;

        for (int i = 0; i < 5; ++i) {
            auto *memento = new PgpKeyMemento();
            QVERIFY(memento->start(u"5B8D88290B819F70CAB1E090F8971E06FD551F2C"_s));
            QVERIFY(memento->isRunning());
            QVERIFY(memento->mJob);
            jobs.append(memento->mJob);
            memento->detach();
            QVERIFY(!memento->isRunning());
            delete memento;
        }

        // Also test destruction without calling detach() first.
        {
            PgpKeyMemento memento;
            QVERIFY(memento.start(u"5B8D88290B819F70CAB1E090F8971E06FD551F2C"_s));
            QVERIFY(memento.isRunning());
            QVERIFY(memento.mJob);
            jobs.append(memento.mJob);
        }

        // Every canceled job must finish and self-delete cleanly without leaking.
        for (const auto &job : jobs) {
            QTRY_VERIFY_WITH_TIMEOUT(job.isNull(), 10000);
        }
    }

    void testAsyncKeyLookupCompletes()
    {
        PgpKeyMemento memento;
        QSignalSpy updateSpy(&memento, &PgpKeyMemento::update);
        QVERIFY(memento.start(u"5B8D88290B819F70CAB1E090F8971E06FD551F2C"_s));
        QVERIFY(memento.isRunning());
        QVERIFY(memento.mJob);
        QPointer<QGpgME::KeyListJob> job = memento.mJob;
        QVERIFY(updateSpy.wait(10000));
        QVERIFY(!memento.isRunning());
        QVERIFY2(memento.error().isEmpty(), qPrintable(memento.error()));
        QTRY_VERIFY_WITH_TIMEOUT(job.isNull(), 10000);
    }
};

QTEST_MAIN(PgpKeyMementoTest)
#include "pgpkeymementotest.moc"
