/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#ifndef SPKREVIEWSBACKEND_H
#define SPKREVIEWSBACKEND_H

#include "ReviewsBackend/AbstractReviewsBackend.h"

class SpkBackend;

/// spk has no reviews: every answer is empty.
class SpkReviewsBackend : public AbstractReviewsBackend
{
    Q_OBJECT

public:
    explicit SpkReviewsBackend(SpkBackend *parent = nullptr);

    void login() override
    {
    }
    void logout() override
    {
    }
    void registerAndLogin() override
    {
    }

    Q_SCRIPTABLE Rating ratingForApplication(AbstractResource *) const override;
    void deleteReview(Review *) override
    {
    }
    ReviewsJob *fetchReviews(AbstractResource *app, int page = 1) override;
    bool isFetching() const override
    {
        return false;
    }
    bool isReviewable() const override
    {
        return false;
    }
    void flagReview(Review *, const QString &, const QString &) override
    {
    }
    void submitUsefulness(Review *, bool) override
    {
    }
    bool isResourceSupported(AbstractResource *) const override
    {
        return false;
    }
    bool supportsNameChange() const override
    {
        return false;
    }

protected:
    ReviewsJob *sendReview(AbstractResource *, const QString &, const QString &, const QString &, const QString &) override
    {
        auto ret = new ReviewsJob;
        ret->deleteLater();
        return ret;
    }
    QString userName() const override
    {
        return QString();
    }
};

#endif
