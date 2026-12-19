# SPDX-FileCopyrightText: 2026 Smech Labs contributors
# SPDX-License-Identifier: BSD-3-Clause

find_package(KF6Auth CONFIG REQUIRED)

set(spkbackend_SRCS
    SpkAuthActionFactory.cpp
    SpkAuthActionFactory.h
    SpkBackend.cpp
    SpkBackend.h
    SpkResource.cpp
    SpkResource.h
    SpkReviewsBackend.cpp
    SpkReviewsBackend.h
    SpkRunner.h
    SpkTransaction.cpp
    SpkTransaction.h
    SpkUpdater.cpp
    SpkUpdater.h
)

ecm_qt_declare_logging_category(
    spkbackend_SRCS
    HEADER spk_backend_logging.h
    IDENTIFIER LOG_SPK
    CATEGORY_NAME org.kde.plasma.discover.spk
    DEFAULT_SEVERITY Debug
)

add_library(spk-backend MODULE ${spkbackend_SRCS})

target_link_libraries(spk-backend
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Concurrent
        KF6::AuthCore
        KF6::ConfigCore
        KF6::CoreAddons
        KF6::I18n
        Discover::Common
        AppStreamQt
)

# KAuth helper: runs spk as root on behalf of the user (after polkit asks)
add_executable(spk_kauth_helper SpkAuthHelper.cpp SpkAuthHelper.h)
target_link_libraries(spk_kauth_helper
    Qt::Core
    KF6::AuthCore
)

kauth_install_actions(org.kde.discover.spkbackend org.kde.discover.spkbackend.actions)
kauth_install_helper_files(spk_kauth_helper org.kde.discover.spkbackend root)

install(TARGETS spk-backend DESTINATION ${KDE_INSTALL_PLUGINDIR}/discover)
# Discover reads the application categories from <backend name>-categories.xml (copy of the PackageKit one)
install(FILES spk-backend-categories.xml DESTINATION ${KDE_INSTALL_DATADIR}/libdiscover/categories)
install(TARGETS spk_kauth_helper DESTINATION ${KAUTH_HELPER_INSTALL_DIR})

if (BUILD_TESTING)
    add_subdirectory(autotests)
endif()
