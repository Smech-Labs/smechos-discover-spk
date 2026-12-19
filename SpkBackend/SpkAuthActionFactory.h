/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKAUTHACTIONFACTORY_H
#define SPKAUTHACTIONFACTORY_H

#include <QString>

#include <KAuth/ExecuteJob>

/// The privileged operations. Each one asks polkit once and runs the spk command as root in the KAuth helper.
namespace ActionFactory
{
KAuth::ExecuteJob *createUpdateAction(); // refresh the repository metadata
KAuth::ExecuteJob *createUpgradeAction();
KAuth::ExecuteJob *createInstallAction(const QString &pkgName);
KAuth::ExecuteJob *createRemoveAction(const QString &pkgName);
}

#endif
