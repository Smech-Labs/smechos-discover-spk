#!/bin/bash
# Builds a throwaway spk test environment in ~/spk-dtest: a local repository with a stub Firefox package, a spk wrapper
# (use it as SPK_BINARY) and an AppStream catalog entry for org.mozilla.firefox under /var/cache/swcatalog (needs sudo).
# Needs: rpm-build, createrepo_c, a spk build in ~/spk-target/release/spk.
set -e
T=$HOME/spk-dtest; rm -rf $T; mkdir -p $T/repos.d $T/cache $T/root $T/rpmbuild/{SPECS,SOURCES,RPMS,BUILD}
cat > $T/rpmbuild/SPECS/firefox.spec <<'SPEC'
Name: firefox
Version: 150.0
Release: 1.smech1
Summary: Mozilla Firefox web browser (test stub)
License: MPL-2.0
BuildArch: noarch
%description
A stand-in for Firefox used to test the spk backend of Discover.
%install
mkdir -p %{buildroot}/usr/share/applications %{buildroot}/usr/bin
printf '[Desktop Entry]\nType=Application\nName=Firefox\nExec=firefox\n' > %{buildroot}/usr/share/applications/org.mozilla.firefox.desktop
printf '#!/bin/sh\necho firefox stub\n' > %{buildroot}/usr/bin/firefox; chmod 755 %{buildroot}/usr/bin/firefox
%files
/usr/share/applications/org.mozilla.firefox.desktop
/usr/bin/firefox
SPEC
rpmbuild --define "_topdir $T/rpmbuild" -bb $T/rpmbuild/SPECS/firefox.spec > /dev/null 2>&1
mkdir -p $T/repo/x86_64 && cp $T/rpmbuild/RPMS/noarch/firefox-*.rpm $T/repo/x86_64/ && createrepo_c -q $T/repo/x86_64
cat > $T/repos.d/test.repo <<REPO
[test]
name=spk discover test
baseurl=file://$T/repo/\$basearch
enabled=1
gpgcheck=0
repo_gpgcheck=0
REPO
rpm --root $T/root --initdb 2>/dev/null || true
cat > $T/spk <<WRAP
#!/bin/bash
export SPK_REPO_DIR=$T/repos.d SPK_ROOT=$T/root SPK_CACHE_DIR=$T/cache
exec $HOME/spk-target/release/spk "\$@"
WRAP
chmod +x $T/spk
$T/spk update
$T/spk --json -C list available | head -c 300; echo
# AppStream catalog entry (what the repository's compose step will generate for Firefox)
sudo -n mkdir -p /var/cache/swcatalog/xml
sudo -n tee /var/cache/swcatalog/xml/spk-dtest.xml > /dev/null <<XML
<?xml version="1.0" encoding="UTF-8"?>
<components version="0.16" origin="spk-dtest">
  <component type="desktop-application">
    <id>org.mozilla.firefox</id>
    <name>Firefox</name>
    <summary>Fast, private and safe web browser</summary>
    <description><p>Firefox is a web browser.</p></description>
    <pkgname>firefox</pkgname>
    <categories><category>Network</category><category>WebBrowser</category></categories>
    <launchable type="desktop-id">org.mozilla.firefox.desktop</launchable>
  </component>
</components>
XML
echo "test env ready in $T"
