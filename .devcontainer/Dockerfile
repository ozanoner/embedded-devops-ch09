FROM espressif/idf:v6.0

ENV LC_ALL=C.UTF-8
ENV LANG=C.UTF-8

ARG PIP_VERSION=26.3.1
ARG WOKWI_CLI_VERSION=0.29.1
ARG PYTEST_VERSION=9.2.0
ARG IDF_CI_VERSION=1.6.3
ARG PYTEST_EMBEDDED_IDF_VERSION=2.12.0
ARG PYTEST_EMBEDDED_WOKWI_VERSION=2.12.0
ARG GITLEAKS_VERSION=8.30.1
ARG GH_VERSION=2.107.0
ARG GH_ACTIONS_LOCK_VERSION=0.5.1
ARG ESP_IDF_SBOM_VERSION=1.5.0

# Ubuntu 24.04 archive versions
ARG UDEV_VERSION=255.4-1ubuntu8.19
ARG TREE_VERSION=2.1.1-2ubuntu3.24.04.2
ARG VIM_TINY_VERSION=2:9.1.0016-1ubuntu7.20
ARG JQ_VERSION=1.7.1-3ubuntu0.24.04.3

ARG LLVM_18_VERSION=1:18.1.3-1ubuntu1

RUN apt-get update -y && apt-get install udev=${UDEV_VERSION} tree=${TREE_VERSION} vim-tiny=${VIM_TINY_VERSION} jq=${JQ_VERSION} -y

RUN echo "source /opt/esp/idf/export.sh > /dev/null 2>&1" >> ~/.bashrc
RUN echo "set -o vi" >> ~/.bashrc

RUN curl -fsSL -o /usr/local/bin/wokwi-cli \
    "https://github.com/wokwi/wokwi-cli/releases/download/v${WOKWI_CLI_VERSION}/wokwi-cli-linuxstatic-x64" \
    && chmod +x /usr/local/bin/wokwi-cli \
    && wokwi-cli --version
RUN bash -c "source /opt/esp/idf/export.sh && python -m pip install --upgrade pip==${PIP_VERSION} && python -m pip install pytest==${PYTEST_VERSION} idf-ci==${IDF_CI_VERSION} pytest-embedded-idf==${PYTEST_EMBEDDED_IDF_VERSION} pytest-embedded-wokwi==${PYTEST_EMBEDDED_WOKWI_VERSION}"


RUN apt-get update -y && apt-get install clang-tidy clang-tidy-18=${LLVM_18_VERSION} -y

RUN curl -fsSL -o /tmp/gitleaks.tar.gz \
    "https://github.com/gitleaks/gitleaks/releases/download/v${GITLEAKS_VERSION}/gitleaks_${GITLEAKS_VERSION}_linux_x64.tar.gz" \
    && tar -xzf /tmp/gitleaks.tar.gz -C /usr/local/bin gitleaks \
    && rm /tmp/gitleaks.tar.gz \
    && gitleaks version

RUN curl -fsSL -o /tmp/gh.deb \
    "https://github.com/cli/cli/releases/download/v${GH_VERSION}/gh_${GH_VERSION}_linux_amd64.deb" \
    && apt-get install -y /tmp/gh.deb \
    && rm /tmp/gh.deb \
    && gh --version

RUN gh extension install github/gh-actions-lock --pin v${GH_ACTIONS_LOCK_VERSION} \
    && test -x "$HOME/.local/share/gh/extensions/gh-actions-lock/gh-actions-lock"

RUN bash -c "source /opt/esp/idf/export.sh && python -m pip install esp-idf-sbom==${ESP_IDF_SBOM_VERSION} && esp-idf-sbom --help > /dev/null"

RUN apt-get update -y && apt-get install \
    clang clang-18=${LLVM_18_VERSION} \
    llvm llvm-18=${LLVM_18_VERSION} \
    libclang-rt-18-dev=${LLVM_18_VERSION} -y

ENTRYPOINT [ "/opt/esp/entrypoint.sh" ]

CMD ["/bin/bash", "-c"]
