# GuiGitGnucash — Debian 13

Qt 6 desktop application that creates an AES-256 GPG-encrypted copy of a
GnuCash data file, copies that encrypted file into an existing Git repository,
commits only that backup file, and pushes the current branch to `origin`.

## Install dependencies (Debian 13 / Trixie)

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev gnupg git
```

## Build and run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/GuiGitGnucash
```

## Configure

In the application, select the original GnuCash file, an already-cloned local
Git repository, and enter the GPG passphrase.

The encrypted copy is written beside the original as
`<original-filename>.gpg`, then copied to the selected Git repository. Only
that encrypted file is staged; unrelated working-tree changes are not added.
A commit is created only when the encrypted file has changed. Finally,
`git push -u origin HEAD` sends the current branch to its `origin` remote.

The selected repository must have an `origin` remote and a configured Git
identity. Configure the identity locally if needed:

```sh
git -C /path/to/repository config user.name "Your Name"
git -C /path/to/repository config user.email "you@example.com"
```

Configure SSH keys or another Git credential helper before using push. The
application does not overwrite global Git settings or embed credentials.

GPG is invoked with loopback pinentry and receives the passphrase over stdin,
not as a command-line argument. The application does not log the passphrase.
Keep a separate secure copy of the passphrase: without it, the encrypted
backup cannot be restored.

## Build a Debian package

The project includes a desktop launcher and a scalable SVG application icon.
CMake/CPack installs them into the standard XDG locations and creates a
native `.deb` package.

Install the packaging tools and build dependencies:

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev gnupg git dpkg-dev
```

Build the application and package:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
cd build
cpack -G DEB
```

The package will be created as `build/guigitgnucash_2.0_amd64.deb`
(on amd64). Install it with:

```sh
sudo apt install ./guigitgnucash_2.0_amd64.deb
```

After installation, GuiGitGnucash appears in the desktop application menu.
