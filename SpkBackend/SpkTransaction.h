/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKTRANSACTION_H
#define SPKTRANSACTION_H

#include <Transaction/Transaction.h>

class SpkBackend;
class SpkResource;

class SpkTransaction : public Transaction
{
    Q_OBJECT
public:
    SpkTransaction(SpkResource *res, Role role);
    SpkTransaction(SpkResource *res, const AddonList &list, Role role);

    void cancel() override;
    void proceed() override;

private Q_SLOTS:
    void startTransaction();
    void finishTransactionOK();
    void finishTransactionWithError(const QString &errMsg);

private:
    SpkResource *m_resource;
    SpkBackend *m_backend;
};

#endif
