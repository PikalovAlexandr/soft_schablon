FROM hub.rosa.ru/rosamobile/rosa2021.15-mobile-package-builder-arm64
COPY .rosa/rpm/rosa-schablon-rzd.spec /tmp/project-dependency.spec
RUN dnf install -y \
    lib64qt5serialport-devel \
    lib64qt5bluetooth-devel \
    lib64qt5dbus-devel \
    && dnf clean all
