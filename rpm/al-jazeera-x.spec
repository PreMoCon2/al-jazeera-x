Name: al-jazeera-x
Version: 0.1.1
Release: 1
Summary: Al Jazeera X
License: LicenseRef-AlJazeeraX
Group: Applications/Internet
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(sailfishapp)
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5Gui)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(Qt5Qml)
BuildRequires: pkgconfig(Qt5Quick)
Requires: sailfishsilica-qt5
Obsoletes: harbour-aljazeerax < 0.1.1

%description
A native Sailfish OS reader for the public Al Jazeera news feed.

%prep
%setup -q

%build
%qmake5
%make_build

%install
%qmake5_install

%files
%license LICENSE
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/86x86/apps/%{name}.png
%{_datadir}/icons/hicolor/108x108/apps/%{name}.png
%{_datadir}/icons/hicolor/128x128/apps/%{name}.png
%{_datadir}/icons/hicolor/172x172/apps/%{name}.png
