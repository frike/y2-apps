FROM y2-local-cross:322
COPY *.tar.xz /tmp/sdk/
RUN set -eu; cd /tmp/sdk; for t in *.tar.xz; do tar -xJf "$t"; "./${t%.tar.xz}/install.sh" --prefix=/opt/rust --disable-ldconfig; done
ENV PATH=/opt/rust/bin:$PATH
RUN cargo --version && rustc --version
