/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "SpkTransaction.h"
#include "SpkAuthActionFactory.h"
#include "SpkBackend.h"
#include "SpkResource.h"
#include "spk_backend_logging.h"

#include <KAuth/ExecuteJob>
#include <KLocalizedString>

SpkTransaction::SpkTransaction(SpkResource *res, Role role)
    : SpkTransaction(res, {}, role)
{
}

SpkTransaction::SpkTransaction(SpkResource *res, const AddonList &addons, Transaction::Role role)
    : Transaction(res, role, addons)
    , m_resource(res)
    , m_backend(static_cast<SpkBackend *>(res->backend()))
{
    setCancellable(false);
    setStatus(QueuedStatus);
    startTransaction();
}

void SpkTransaction::proceed()
{
    startTransaction();
}

void SpkTransaction::cancel()
{
    setStatus(CancelledStatus);
}

void SpkTransaction::startTransaction()
{
    KAuth::ExecuteJob *reply = nullptr;
    switch (role()) {
    case InstallRole:
        reply = ActionFactory::createInstallAction(m_resource->packageName());
        break;
    case RemoveRole:
        reply = ActionFactory::createRemoveAction(m_resource->packageName());
        break;
    case ChangeAddonsRole:
        qCWarning(LOG_SPK) << "add-ons are not supported";
        break;
    }
    if (!reply) {
        finishTransactionWithError(i18n("The package manager helper is not available"));
        return;
    }

    QObject::connect(reply, &KAuth::ExecuteJob::result, this, [this](KJob *job) {
        auto *reply = static_cast<KAuth::ExecuteJob *>(job);
        if (reply->error() == 0) {
            finishTransactionOK();
            return;
        }
        QString message = reply->data().value(QLatin1String("errorString"), reply->errorString()).toString();
        if (reply->error() == KAuth::ActionReply::Error::AuthorizationDeniedError) {
            message = i18n("Authorization denied");
        }
        finishTransactionWithError(message);
    });
    QObject::connect(reply, &KAuth::ExecuteJob::percentChanged, this, [this](KJob *, unsigned long percent) {
        if (percent >= 50 && role() == InstallRole) {
            setStatus(CommittingStatus);
        }
        setProgress(static_cast<int>(percent));
    });

    setProgress(0);
    setStatus(role() == InstallRole ? DownloadingStatus : CommittingStatus);
    reply->start();
}

void SpkTransaction::finishTransactionOK()
{
    m_resource->setState(role() == RemoveRole ? AbstractResource::None : AbstractResource::Installed);
    setStatus(DoneStatus);
    m_backend->reload(); // versions, sizes and the updates list may have changed
    deleteLater();
}

void SpkTransaction::finishTransactionWithError(const QString &errMsg)
{
    qCWarning(LOG_SPK) << "transaction failed:" << errMsg;
    Q_EMIT passiveMessage(i18n("Error") + QStringLiteral(":\n") + errMsg);
    setStatus(DoneWithErrorStatus);
    deleteLater();
}
