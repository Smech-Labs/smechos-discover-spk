/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKBACKEND_H
#define SPKBACKEND_H

#include "SpkResource.h"
#include <resources/AbstractResourcesBackend.h>

#include <QFutureWatcher>
#include <QHash>

#include <AppStreamQt/component.h>

class SpkReviewsBackend;
class SpkUpdater;

/// Everything the loader thread learns: packages (installed and newest available) and the AppStream components.
struct SpkLoadResult {
    QHash<QString, SpkPackage> installed;
    QHash<QString, SpkPackage> available;
    QHash<QString, AppStream::Component> components; // by package name
    QString error;
};

class SpkBackend : public AbstractResourcesBackend
{
    Q_OBJECT

public:
    explicit SpkBackend(QObject *parent = nullptr);

    QList<std::shared_ptr<Category>> category() const override;
    int updatesCount() const override;
    AbstractBackendUpdater *backendUpdater() const override;
    AbstractReviewsBackend *reviewsBackend() const override;
    ResultsStream *search(const AbstractResourcesBackend::Filters &filter) override;
    bool isValid() const override;

    Transaction *installApplication(AbstractResource *app) override;
    Transaction *installApplication(AbstractResource *app, const AddonList &addons) override;
    Transaction *removeApplication(AbstractResource *app) override;
    int fetchingUpdatesProgress() const override;
    void checkForUpdates() override;
    QString displayName() const override;
    bool hasApplications() const override;

    QHash<QString, SpkResource *> resources() const
    {
        return m_resources;
    }

    /// Re-read what spk knows (after a transaction, or after the metadata was refreshed).
    void reload();

public Q_SLOTS:
    void setFetchingUpdatesProgress(int percent);
    void finishCheckForUpdates();

private Q_SLOTS:
    void onLoaded();

private:
    void fetchUserCache();
    static SpkLoadResult load();
    QVector<StreamResult> results(const AbstractResourcesBackend::Filters &filter) const;
    QVector<StreamResult> findByUrl(const QUrl &url) const;

    QHash<QString, SpkResource *> m_resources;
    SpkUpdater *m_updater;
    SpkReviewsBackend *m_reviews;
    QFutureWatcher<SpkLoadResult> m_watcher;
    bool m_fetching = false;
    int m_fetchProgress = 0;
    QString m_loadError;
    /** Whether this backend reads its own copy of the package lists, fetched without root. */
    bool m_userCache = false;
    bool m_userCacheTried = false;
};

#endif
