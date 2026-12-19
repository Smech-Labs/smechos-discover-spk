/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "SpkAuthActionFactory.h"
#include "spk_backend_logging.h"

#include <KAuth/Action>
#include <KLocalizedString>

namespace ActionFactory
{
static KAuth::Action makeAction(const QString &what, int timeoutMs)
{
    KAuth::Action action(QStringLiteral("org.kde.discover.spkbackend.pkgmgmt"));
    action.setHelperId(QStringLiteral("org.kde.discover.spkbackend"));
    if (!action.isValid()) {
        qCWarning(LOG_SPK) << "the KAuth action is not valid";
        return action;
    }
    static const KAuth::Action::DetailsMap details{{KAuth::Action::AuthDetail::DetailMessage, i18n("Package management")}};
    action.setDetailsV2(details);
    action.setTimeout(timeoutMs);
    action.addArgument(QLatin1String("pkgAction"), what);
    return action;
}

KAuth::ExecuteJob *createUpdateAction()
{
    KAuth::Action action = makeAction(QStringLiteral("update"), 5 * 60 * 1000);
    return action.isValid() ? action.execute() : nullptr;
}

KAuth::ExecuteJob *createUpgradeAction()
{
    KAuth::Action action = makeAction(QStringLiteral("upgrade"), 3 * 60 * 60 * 1000);
    return action.isValid() ? action.execute() : nullptr;
}

KAuth::ExecuteJob *createInstallAction(const QString &pkgName)
{
    KAuth::Action action = makeAction(QStringLiteral("install"), 60 * 60 * 1000);
    if (!action.isValid()) {
        return nullptr;
    }
    action.addArgument(QLatin1String("pkgName"), pkgName);
    return action.execute();
}

KAuth::ExecuteJob *createRemoveAction(const QString &pkgName)
{
    KAuth::Action action = makeAction(QStringLiteral("remove"), 60 * 60 * 1000);
    if (!action.isValid()) {
        return nullptr;
    }
    action.addArgument(QLatin1String("pkgName"), pkgName);
    return action.execute();
}
}
