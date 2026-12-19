/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKRESOURCE_H
#define SPKRESOURCE_H

#include <AppStreamQt/component.h>
#include <resources/AbstractResource.h>

/// One package as `spk --json` describes it.
struct SpkPackage {
    QString name;
    QString arch;
    QString rpmevr;
    QString repo;
    QString summary;
    QString description;
    QString url;
    QString license;
    quint64 downloadSize = 0;
    quint64 installSize = 0;
    bool installed = false;

    bool isValid() const
    {
        return !name.isEmpty();
    }
};

class SpkResource : public AbstractResource
{
    Q_OBJECT

public:
    SpkResource(const SpkPackage &installed, const SpkPackage &available, const AppStream::Component &component, AbstractResource::Type type, AbstractResourcesBackend *parent);

    QList<PackageState> addonsInformation() override;
    QString section() override;
    QString origin() const override;
    QString longDescription() override;
    QString availableVersion() const override;
    QString installedVersion() const override;
    QJsonArray licenses() override;
    quint64 size() override;
    QUrl homepage() override;
    QUrl helpURL() override;
    QUrl bugURL() override;
    QUrl donationURL() override;
    bool hasCategory(const QString &category) const override;
    AbstractResource::State state() override;
    QVariant icon() const override;
    QString comment() override;
    QString name() const override;
    QString packageName() const override;
    AbstractResource::Type type() const override
    {
        return m_type;
    }
    bool canExecute() const override;
    void invokeApplication() const override;
    void fetchChangelog() override;
    void fetchScreenshots() override;
    QString appstreamId() const override;
    QUrl url() const override;
    QString author() const override;
    QString sourceIcon() const override;
    QDate releaseDate() const override;

    void setState(State state);
    /// Update what is known about the package after a refresh.
    void setPackages(const SpkPackage &installed, const SpkPackage &available);
    void setAppStreamData(const AppStream::Component &component);
    void setUpgradeTo(const QString &rpmevr);

private:
    bool hasAppStreamData() const;
    const SpkPackage &shown() const
    {
        return m_available.isValid() ? m_available : m_installed;
    }

    AbstractResource::State m_state = AbstractResource::None;
    AbstractResource::Type m_type;
    SpkPackage m_installed;
    SpkPackage m_available;
    QString m_upgradeTo;
    AppStream::Component m_appsC;
};

#endif
