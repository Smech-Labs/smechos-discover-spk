/*
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKRUNNER_H
#define SPKRUNNER_H

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QString>
#include <QStringList>

namespace Spk
{
/// The spk program. `SPK_BINARY` overrides it for tests.
inline QString program()
{
    return qEnvironmentVariable("SPK_BINARY", QStringLiteral("/usr/bin/spk"));
}

/// The message of the last `{"event":"error"}` line, or the first line of stderr.
inline QString errorOf(const QByteArray &out, const QByteArray &err)
{
    const QList<QByteArray> lines = out.split('\n');
    for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
        const QJsonObject o = QJsonDocument::fromJson(*it).object();
        if (o.value(QLatin1String("event")).toString() == QLatin1String("error")) {
            return o.value(QLatin1String("message")).toString();
        }
    }
    return QString::fromUtf8(err).trimmed().section(QLatin1Char('\n'), 0, 0);
}

/// Run `spk --json <args>` and parse its output (one JSON value). Returns an empty document and fills `error` on
/// failure. Queries run unprivileged and read the cached metadata (`-C`) unless the caller leaves it out.
inline QJsonDocument query(const QStringList &args, QString *error = nullptr, int timeoutMs = 180000)
{
    QProcess p;
    p.start(program(), QStringList{QStringLiteral("--json")} + args);
    if (!p.waitForStarted(10000)) {
        if (error) {
            *error = QStringLiteral("cannot run %1").arg(program());
        }
        return {};
    }
    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        if (error) {
            *error = QStringLiteral("spk did not answer in time");
        }
        return {};
    }
    const QByteArray out = p.readAllStandardOutput();
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        if (error) {
            *error = errorOf(out, p.readAllStandardError());
        }
        return {};
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(out, &pe);
    if (pe.error != QJsonParseError::NoError) {
        if (error) {
            *error = QStringLiteral("spk gave unreadable output: %1").arg(pe.errorString());
        }
        return {};
    }
    return doc;
}

/// Package names given to the privileged helper must be plain: no option can be smuggled in.
inline bool validPackageName(const QString &name)
{
    if (name.isEmpty() || name.size() > 200 || !name.at(0).isLetterOrNumber()) {
        return false;
    }
    for (const QChar c : name) {
        if (!(c.isLetterOrNumber() || c == QLatin1Char('.') || c == QLatin1Char('_') || c == QLatin1Char('+') || c == QLatin1Char('-'))) {
            return false;
        }
    }
    return true;
}
} // namespace Spk

#endif
