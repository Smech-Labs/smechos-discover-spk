/*
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

// Loads the spk backend plugin the way Discover does and asks it for Firefox.
// Environment: SPK_BACKEND_PLUGIN (path of spk-backend.so), SPK_BINARY (a spk wrapper with a test repository, see
// tests/make-test-env.sh), and the AppStream catalog entry for org.mozilla.firefox installed under /var/cache/swcatalog.

#include <QPluginLoader>
#include <QSignalSpy>
#include <QTest>

#include <resources/AbstractResource.h>
#include <resources/AbstractResourcesBackend.h>

class SpkBackendTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QPluginLoader loader(QString::fromLocal8Bit(qgetenv("SPK_BACKEND_PLUGIN")));
        auto *factory = qobject_cast<AbstractResourcesBackendFactory *>(loader.instance());
        QVERIFY2(factory, qPrintable(loader.errorString()));
        const auto backends = factory->newInstance(this, QStringLiteral("spk-backend"));
        QCOMPARE(backends.size(), 1);
        m_backend = backends.first();
        QVERIFY(m_backend->isValid());
        // the backend reports 100 once spk's packages and the AppStream catalog are loaded
        QTRY_COMPARE_WITH_TIMEOUT(m_backend->fetchingUpdatesProgress(), 100, 120000);
        QVERIFY(m_backend->hasApplications());
        QCOMPARE(m_backend->name(), QStringLiteral("spk-backend"));
    }

    void findsFirefoxByAppStreamUrl()
    {
        AbstractResourcesBackend::Filters f;
        f.resourceUrl = QUrl(QStringLiteral("appstream://org.mozilla.firefox"));
        auto *stream = m_backend->search(f);
        QVector<StreamResult> found;
        connect(stream, &ResultsStream::resourcesFound, this, [&found](const QVector<StreamResult> &r) {
            found += r;
        });
        QSignalSpy destroyed(stream, &QObject::destroyed);
        QTRY_VERIFY_WITH_TIMEOUT(!found.isEmpty() || destroyed.count() > 0, 10000);
        QCOMPARE(found.size(), 1);
        AbstractResource *res = found.first().resource;
        QCOMPARE(res->name(), QStringLiteral("Firefox")); // from the AppStream catalog
        QCOMPARE(res->packageName(), QStringLiteral("firefox")); // from spk
        QCOMPARE(res->appstreamId(), QStringLiteral("org.mozilla.firefox"));
        QCOMPARE(res->backend(), m_backend);
        QCOMPARE(res->state(), AbstractResource::None);
        QVERIFY(!res->isInstalled());
        QCOMPARE(res->availableVersion(), QStringLiteral("150.0-1.smech1"));
        QCOMPARE(res->type(), AbstractResource::Application);
        QVERIFY(res->hasCategory(QStringLiteral("WebBrowser")));
        QVERIFY(res->size() > 0);
    }

    void findsFirefoxBySearchText()
    {
        AbstractResourcesBackend::Filters f;
        f.search = QStringLiteral("firefox");
        auto *stream = m_backend->search(f);
        QVector<StreamResult> found;
        connect(stream, &ResultsStream::resourcesFound, this, [&found](const QVector<StreamResult> &r) {
            found += r;
        });
        QTRY_VERIFY_WITH_TIMEOUT(!found.isEmpty(), 10000);
        QCOMPARE(found.first().resource->packageName(), QStringLiteral("firefox"));
    }

    void unknownApplicationIsNotFound()
    {
        AbstractResourcesBackend::Filters f;
        f.resourceUrl = QUrl(QStringLiteral("appstream://org.example.nothing"));
        auto *stream = m_backend->search(f);
        QVector<StreamResult> found;
        connect(stream, &ResultsStream::resourcesFound, this, [&found](const QVector<StreamResult> &r) {
            found += r;
        });
        QTest::qWait(500);
        QVERIFY(found.isEmpty());
    }

private:
    AbstractResourcesBackend *m_backend = nullptr;
};

QTEST_MAIN(SpkBackendTest)
#include "SpkBackendTest.moc"
