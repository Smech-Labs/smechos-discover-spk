/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "SpkAuthHelper.h"
#include "SpkRunner.h"

// The helper runs as root: it never honors SPK_BINARY, only the installed program.
static const QString kSpk = QStringLiteral("/usr/bin/spk");

#include <KAuth/HelperSupport>

#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

using namespace KAuth;

static ActionReply failure(const QString &what, int code = 1)
{
    ActionReply r = ActionReply::HelperErrorReply();
    r.setError(code);
    r.setErrorDescription(what);
    r.setData({{QLatin1String("errorString"), what}});
    return r;
}

ActionReply SpkAuthHelper::pkgmgmt(const QVariantMap &args)
{
    HelperSupport::progressStep(0);
    const QString action = args.value(QLatin1String("pkgAction")).toString();
    const QString pkg = args.value(QLatin1String("pkgName")).toString();

    QStringList spkArgs{QStringLiteral("--json"), QStringLiteral("-y")};
    if (action == QLatin1String("update")) {
        spkArgs << QStringLiteral("update");
    } else if (action == QLatin1String("upgrade")) {
        spkArgs << QStringLiteral("upgrade");
    } else if (action == QLatin1String("install") || action == QLatin1String("remove")) {
        // The name comes from the unprivileged caller: it must be a plain package name, never an option.
        if (!Spk::validPackageName(pkg)) {
            return failure(QStringLiteral("invalid package name"), ActionReply::InvalidActionError);
        }
        spkArgs << action << pkg;
    } else {
        return failure(QStringLiteral("unknown action '%1'").arg(action), ActionReply::NoSuchActionError);
    }

    QProcess spk;
    spk.setProcessChannelMode(QProcess::SeparateChannels);
    spk.start(kSpk, spkArgs);
    if (!spk.waitForStarted(10000)) {
        return failure(QStringLiteral("cannot run %1").arg(kSpk));
    }

    QString errorMessage;
    QByteArray pending;
    // Progress: downloads count for the first half, applying jumps to 60 %, done is 100 %.
    auto handleLine = [&](const QByteArray &line) {
        const QJsonObject o = QJsonDocument::fromJson(line).object();
        const QString ev = o.value(QLatin1String("event")).toString();
        if (ev == QLatin1String("downloaded")) {
            const double total = o.value(QLatin1String("total")).toDouble(1);
            HelperSupport::progressStep(int(50.0 * o.value(QLatin1String("done")).toDouble() / (total > 0 ? total : 1)));
        } else if (ev == QLatin1String("applying")) {
            HelperSupport::progressStep(60);
        } else if (ev == QLatin1String("error")) {
            errorMessage = o.value(QLatin1String("message")).toString();
        }
    };
    while (spk.state() != QProcess::NotRunning || spk.bytesAvailable() > 0) {
        spk.waitForReadyRead(500);
        pending += spk.readAllStandardOutput();
        int nl;
        while ((nl = pending.indexOf('\n')) >= 0) {
            handleLine(pending.left(nl));
            pending.remove(0, nl + 1);
        }
        if (HelperSupport::isStopped()) {
            spk.terminate();
            spk.waitForFinished(5000);
            return failure(QStringLiteral("cancelled"));
        }
    }
    if (!pending.isEmpty()) {
        handleLine(pending);
    }

    if (spk.exitStatus() != QProcess::NormalExit || spk.exitCode() != 0) {
        if (errorMessage.isEmpty()) {
            errorMessage = QString::fromUtf8(spk.readAllStandardError()).trimmed();
        }
        return failure(errorMessage.isEmpty() ? QStringLiteral("spk failed") : errorMessage);
    }
    HelperSupport::progressStep(100);
    return ActionReply::SuccessReply();
}

KAUTH_HELPER_MAIN("org.kde.discover.spkbackend", SpkAuthHelper)
