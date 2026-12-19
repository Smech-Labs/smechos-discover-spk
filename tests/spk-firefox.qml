// SPDX-FileCopyrightText: 2026 Smech Labs contributors
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
//
// Run with Discover's test runner (needs DiscoverTest.qml next to it):
//   plasma-discover --backends spk-backend --test spk-firefox.qml
// Acceptance test (Smech): Discover recognizes spk, chooses it as a backend, and finds Firefox, ready to install.
import QtQuick
import QtTest
import org.kde.discover as Discover

DiscoverTest {
    function test_firefoxIsFoundThroughSpk() {
        app.openApplication("appstream://org.mozilla.firefox")
        verify(waitForSignal(appRoot.stack, "currentItemChanged"))
        verify(appRoot.stack.currentItem, "Firefox has a page")

        var button = findChild(appRoot.stack.currentItem, "InstallApplicationButton")
        verify(button, "the page has an install button")
        verify(button.application, "the button belongs to a resource")
        compare(button.application.name, "Firefox")
        compare(button.application.packageName, "firefox")
        compare(button.application.backend.name, "spk-backend", "the resource comes from the spk backend")
        verify(!button.isActive, "nothing is installing yet")
        // Set SPK_DISCOVER_INSTALL=1 in a VM with polkit to also click it:
        if (Qt.application.arguments.indexOf("--install") >= 0) {
            button.click()
            verify(button.isActive)
            verify(waitForSignal(button, "isActiveChanged", 600000))
            compare(button.application.state, 2 /* Installed */)
        }
    }
}
