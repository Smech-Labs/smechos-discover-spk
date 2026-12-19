/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "SpkUpdater.h"
#include "SpkAuthActionFactory.h"
#include "SpkBackend.h"
#include "SpkResource.h"
#include "SpkRunner.h"
#include "spk_backend_logging.h"

#include <KAuth/ExecuteJob>
#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonObject>
#include <QtConcurrentRun>

SpkUpdater::SpkUpdater(SpkBackend *parent)
    : AbstractBackendUpdater(parent)
    , m_backend(parent)
{
}

void SpkUpdater::prepare()
{
    // the marked set is what the user will upgrade; start with everything
    m_marked = m_all;
}

bool SpkUpdater::hasUpdates() const
{
    return m_updatesCount > 0;
}

qreal SpkUpdater::progress() const
{
    return m_progress;
}

void SpkUpdater::removeResources(const QList<AbstractResource *> &apps)
{
    for (AbstractResource *a : apps) {
        m_marked.remove(a);
    }
}

void SpkUpdater::addResources(const QList<AbstractResource *> &apps)
{
    for (AbstractResource *a : apps) {
        m_marked.insert(a);
    }
}

QList<AbstractResource *> SpkUpdater::toUpdate() const
{
    return m_all.values();
}

QDateTime SpkUpdater::lastUpdate() const
{
    return m_lastUpdate;
}

bool SpkUpdater::isCancelable() const
{
    return false;
}

bool SpkUpdater::isProgressing() const
{
    return m_progressing;
}

bool SpkUpdater::isFetchingUpdates() const
{
    return m_backend->fetchingUpdatesProgress() != 100;
}

bool SpkUpdater::isMarked(AbstractResource *res) const
{
    return m_marked.contains(res);
}

void SpkUpdater::fetchChangelog() const
{
}

double SpkUpdater::updateSize() const
{
    double sum = 0.0;
    for (AbstractResource *res : m_marked) {
        sum += res->size();
    }
    return sum;
}

quint64 SpkUpdater::downloadSpeed() const
{
    return 0;
}

void SpkUpdater::cancel()
{
}

void SpkUpdater::proceed()
{
}

void SpkUpdater::readUpgrades()
{
    const QJsonDocument doc = Spk::query({QStringLiteral("-C"), QStringLiteral("list"), QStringLiteral("updates")});
    m_all.clear();
    const auto resources = m_backend->resources();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        SpkResource *res = resources.value(o.value(QLatin1String("name")).toString(), nullptr);
        if (!res) {
            continue;
        }
        res->setUpgradeTo(o.value(QLatin1String("rpmevr")).toString());
        res->setState(AbstractResource::Upgradeable);
        m_all.insert(res);
    }
    m_marked = m_all;
    if (m_updatesCount != m_all.size()) {
        m_updatesCount = m_all.size();
        Q_EMIT updatesCountChanged(m_updatesCount);
    }
}

void SpkUpdater::startCheckForUpdates()
{
    KAuth::ExecuteJob *reply = ActionFactory::createUpdateAction();
    if (!reply) {
        Q_EMIT passiveMessage(i18n("The package manager helper is not available"));
        Q_EMIT checkForUpdatesFinished();
        return;
    }
    QObject::connect(reply, &KAuth::ExecuteJob::result, this, [this](KJob *job) {
        if (job->error() == 0) {
            m_lastUpdate = QDateTime::currentDateTime();
        } else {
            handleError(job);
        }
        m_progressing = false;
        Q_EMIT progressingChanged(m_progressing);
        Q_EMIT checkForUpdatesFinished();
    });
    QObject::connect(reply, &KAuth::ExecuteJob::percentChanged, this, [this](KJob *, unsigned long percent) {
        Q_EMIT fetchingUpdatesProgressChanged(static_cast<int>(percent));
        Q_EMIT progressChanged(static_cast<qreal>(percent));
    });
    m_progressing = true;
    Q_EMIT progressingChanged(m_progressing);
    reply->start();
}

void SpkUpdater::start()
{
    KAuth::ExecuteJob *reply = ActionFactory::createUpgradeAction();
    if (!reply) {
        Q_EMIT passiveMessage(i18n("The package manager helper is not available"));
        return;
    }
    QObject::connect(reply, &KAuth::ExecuteJob::result, this, [this](KJob *job) {
        if (job->error() != 0) {
            handleError(job);
        }
        m_progressing = false;
        Q_EMIT progressingChanged(m_progressing);
        m_backend->reload();
    });
    QObject::connect(reply, &KAuth::ExecuteJob::percentChanged, this, [this](KJob *, unsigned long percent) {
        if (qreal(percent) != m_progress) {
            m_progress = qreal(percent);
            Q_EMIT progressChanged(m_progress);
        }
    });
    m_progressing = true;
    m_progress = 0.0;
    Q_EMIT progressingChanged(m_progressing);
    reply->start();
}

void SpkUpdater::handleError(KJob *job)
{
    auto *reply = static_cast<KAuth::ExecuteJob *>(job);
    if (reply->error() == KAuth::ActionReply::Error::AuthorizationDeniedError) {
        Q_EMIT passiveMessage(i18n("Authorization denied"));
        return;
    }
    QString message = reply->data().value(QLatin1String("errorString"), reply->errorString()).toString();
    if (message.isEmpty()) {
        message = reply->errorText();
    }
    qCWarning(LOG_SPK) << "helper error:" << message << reply->error();
    Q_EMIT passiveMessage(i18n("Error") + QStringLiteral(":\n") + message);
}
