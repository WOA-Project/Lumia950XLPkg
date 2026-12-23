#!/bin/bash
# Travis CI environment bootstrapper (run this as root user)
# Stage 0
#
# Copyright 2018, Bingxing Wang. <uefi-oss-projects@imbushuo.net>
# All rights reserved.
#

# Permission check
if [[ $EUID -ne 0 ]]; then
   echo "This script must be run as root." 
   exit 1
fi

echo "Installing build components..."

# Host utilities
apt-get install git-core git
apt-get install build-essential
apt-get install -y python3

# PowerShell
# Import the public repository GPG keys
curl https://packages.microsoft.com/keys/microsoft.asc | apt-key add -

# Register the Microsoft Ubuntu repository
curl https://packages.microsoft.com/config/ubuntu/20.04/prod.list | tee /etc/apt/sources.list.d/microsoft.list

# Update the list of products
apt-get update

# Install PowerShell
apt-get install -y powershell

# Linaro Toolchains
# releases.linaro.org no longer serves these; Arm hosts the same archives.
# Stop here if the toolchain is unavailable, as nothing can be built without it.
toolchain=gcc-linaro-7.5.0-2019.12-x86_64_aarch64-elf.tar.xz
cd /opt || exit 1
wget -nv -O "$toolchain" "https://developer.arm.com/-/cdn-downloads/permalink/legacy-linaro-gnu-toolchains/7.5-2019.12/$toolchain" || exit 1
echo "73689fb3e71beeecebd6434d60efad4cb926153d48399e4d16fb45395d9c81a0  $toolchain" | sha256sum -c - || exit 1
tar xf "$toolchain" || exit 1

# Skip ACPI toolchain (prebuilt tables)

echo "Build components are ready. If you would like to build ACPI tables, please install recent acpica tools."
