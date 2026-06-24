Name:           rosa-schablon-rzd
Summary:        RZD PTA instrument template client for ROSA Mobile
Version:        0.1.0
Release:        1
Group:          Graphical desktop/KDE
License:        Proprietary
URL:            https://developer.rosa.ru/

%global debug_package %{nil}

Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  ninja
BuildRequires:  gcc-c++
BuildRequires:  cmake(Qt5Core)
BuildRequires:  cmake(Qt5Gui)
BuildRequires:  cmake(Qt5Qml)
BuildRequires:  cmake(Qt5Quick)
BuildRequires:  cmake(Qt5Widgets)
BuildRequires:  cmake(Qt5Network)
BuildRequires:  cmake(Qt5SerialPort)
BuildRequires:  cmake(Qt5Bluetooth)
BuildRequires:  cmake(Qt5DBus)
BuildRequires:  lib64qt5serialport-devel
BuildRequires:  lib64qt5bluetooth-devel
BuildRequires:  lib64qt5dbus-devel

Requires:       lib64qt5core5
Requires:       lib64qt5gui5
Requires:       lib64qt5widgets5
Requires:       lib64qt5qml5
Requires:       lib64qt5quick5
Requires:       lib64qt5network5
Requires:       lib64qt5serialport5
Requires:       lib64qt5bluetooth5
Requires:       lib64qt5dbus5
Requires:       fonts-ttf-dejavu

%description
Qt/QML client for RZD PTA instrument template (JSON measurements over Wi-Fi and Bluetooth).

%prep
%autosetup -n rosa-schablon-rzd-%{version}

%build
cmake -B build -DCMAKE_BUILD_TYPE=Release -DRZD_DEBUG_BUILD=OFF -G Ninja
cmake --build build -j1

%install
install -Dpm 0755 build/schablon-rzd_rosa %{buildroot}%{_bindir}/schablon-rzd_rosa
install -Dpm 0755 packaging/schablon-rzd_rosa-launch.bash %{buildroot}%{_bindir}/schablon-rzd_rosa-launch
install -Dpm 0644 metainfo/rosa.schablon-rzd.desktop %{buildroot}%{_kde5_applicationsdir}/rosa.schablon-rzd.desktop
install -Dpm 0644 metainfo/rosa.schablon-rzd.appdata.xml %{buildroot}%{_datadir}/metainfo/rosa.schablon-rzd.appdata.xml
install -Dpm 0644 metainfo/rosa.schablon-rzd.svg %{buildroot}%{_datadir}/icons/hicolor/scalable/apps/rosa.schablon-rzd.svg
install -Dpm 0644 resources/icons/hicolor/128x128/apps/rosa.schablon-rzd.png %{buildroot}%{_datadir}/pixmaps/rosa.schablon-rzd.png
for size in 16 32 48 64 128 192 256 512; do
  install -Dpm 0644 resources/icons/hicolor/${size}x${size}/apps/rosa.schablon-rzd.png \
    %{buildroot}%{_datadir}/icons/hicolor/${size}x${size}/apps/rosa.schablon-rzd.png
done

%files
%{_bindir}/schablon-rzd_rosa
%{_bindir}/schablon-rzd_rosa-launch
%{_kde5_applicationsdir}/rosa.schablon-rzd.desktop
%{_datadir}/metainfo/rosa.schablon-rzd.appdata.xml
%{_datadir}/icons/hicolor/scalable/apps/rosa.schablon-rzd.svg
%{_datadir}/pixmaps/rosa.schablon-rzd.png
%{_datadir}/icons/hicolor/*/apps/rosa.schablon-rzd.png

%changelog
* Wed Jun 24 2026 Builder <build@local> - 0.1.0-1
- Initial ROSA Mobile package for RZD PTA template
