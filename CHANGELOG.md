# Changelog

## 0.1.0

The first release. Needs spk 2.7.1 or newer; built inside Discover 6.8.4.

- Search for applications, open them by AppStream URL, and see the installed ones.
- Install and remove packages, and list and apply updates, through a KAuth helper that runs spk as root after polkit
  authorization. Only plain package names are passed to it.
- With no package lists on the system yet, they are fetched into the user's cache, without asking for a password.
  On that first run the repository's application catalog is not installed, because that needs root.

Release test on Fedora Rawhide: Discover picks spk as its backend, installs Firefox, and Firefox launches.
Removing and upgrading from Discover were not part of that test.
