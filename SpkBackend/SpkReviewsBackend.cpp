/*
 *   SPDX-FileCopyrightText: 2020 Alexey Minnekhanov <alexey.min@gmail.com>
 *   SPDX-FileCopyrightText: 2026 Smech Labs contributors
 *
 *   SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "SpkReviewsBackend.h"
#include "SpkBackend.h"
#include "resources/AbstractResource.h"

SpkReviewsBackend::SpkReviewsBackend(SpkBackend *parent)
    : AbstractReviewsBackend(parent)
{
}

Rating SpkReviewsBackend::ratingForApplication(AbstractResource *) const
{
    return Rating();
}

ReviewsJob *SpkReviewsBackend::fetchReviews(AbstractResource *app, int page)
{
    Q_UNUSED(app);
    Q_UNUSED(page);

    auto ret = new ReviewsJob;
    static const QVector<ReviewPtr> reviews;
    Q_EMIT ret->reviewsReady(reviews, false);
    ret->deleteLater();
    return ret;
}
