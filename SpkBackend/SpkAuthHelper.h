/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKAUTHHELPER_H
#define SPKAUTHHELPER_H

#include <QObject>
#include <QVariantMap>

#include <KAuth/ActionReply>

/// Runs as root through KAuth/polkit. It runs `spk --json -y ...` and turns spk's events into KAuth progress.
class SpkAuthHelper : public QObject
{
    Q_OBJECT
public Q_SLOTS:
    KAuth::ActionReply pkgmgmt(const QVariantMap &args);
};

#endif
