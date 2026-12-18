# C ile Soket Programlama — çalışma ortamı
#
# Windows, macOS ve Linux'ta aynı Linux ortamını sağlamaktadır: gcc, make, gdb, strace,
# ağ araçları (ss, nc, tcpdump, ping) ve 04 için protobuf-c.
#
# Derleme (repo klasöründen):
#   docker build -f docker/Dockerfile -t ghcr.io/omu-ceng-research/sysprog-c:latest .

FROM debian:trixie-slim

# man sayfaları sistem çağrılarını öğrenmek için önemlidir (man 2 socket, man 7 tcp).
# Slim imaj man sayfalarını varsayılan olarak silmektedir; bu kural kaldırılmaktadır.
RUN rm -f /etc/dpkg/dpkg.cfg.d/docker \
    && apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        gdb \
        strace \
        ltrace \
        protobuf-compiler \
        protobuf-c-compiler \
        libprotobuf-c-dev \
        netcat-openbsd \
        iproute2 \
        iputils-ping \
        tcpdump \
        procps \
        psmisc \
        less \
        nano \
        vim-tiny \
        man-db \
        manpages \
        manpages-dev \
        bash-completion \
    && rm -rf /var/lib/apt/lists/*

COPY --chmod=755 docker/giris.sh /usr/local/bin/giris

RUN printf '%s\n' \
    'PS1="\[\e[1;32m\]sysprog-c\[\e[0m\]:\[\e[1;34m\]\w\[\e[0m\]\$ "' \
    'alias ll="ls -lh"' \
    > /etc/profile.d/sysprog.sh \
    && echo '. /etc/profile.d/sysprog.sh' >> /etc/bash.bashrc

WORKDIR /kod
ENTRYPOINT ["giris"]
CMD ["bash"]
