/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKUPDATER_H
#define SPKUPDATER_H

#include "resources/AbstractBackendUpdater.h"

#include <QDateTime>
#include <QSet>

class SpkBackend;
class SpkResource;
class KJob;

class SpkUpdater : public AbstractBackendUpdater
{
    Q_OBJECT
public:
    explicit SpkUpdater(SpkBackend *parent);

    void prepare() override;
    bool hasUpdates() const override;
    qreal progress() const override;
    void removeResources(const QList<AbstractResource *> &apps) override;
    void addResources(const QList<AbstractResource *> &apps) override;
    QList<AbstractResource *> toUpdate() const override;
    QDateTime lastUpdate() const override;
    bool isCancelable() const override;
    bool isProgressing() const override;
    bool isMarked(AbstractResource *res) const override;
    void fetchChangelog() const override;
    double updateSize() const override;
    quint64 downloadSpeed() const override;
    bool isFetchingUpdates() const override;

    int updatesCount() const
    {
        return m_updatesCount;
    }
    /// Ask spk (from its cache, unprivileged) which packages can be upgraded.
    void readUpgrades();
    /// Refresh the repository metadata as root, then report.
    void startCheckForUpdates();

public Q_SLOTS:
    void cancel() override;
    void start() override;
    void proceed() override;

Q_SIGNALS:
    void updatesCountChanged(int count);
    void checkForUpdatesFinished();
    void fetchingUpdatesProgressChanged(int percent);

private:
    void handleError(KJob *job);

    SpkBackend *m_backend;
    QSet<AbstractResource *> m_all;
    QSet<AbstractResource *> m_marked;
    int m_updatesCount = 0;
    bool m_progressing = false;
    qreal m_progress = 0.0;
    QDateTime m_lastUpdate;
};

#endif
