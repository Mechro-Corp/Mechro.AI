#!/bin/bash
# Install Mechro dependencies in WSL/Ubuntu

set -e

echo "Updating apt..."
sudo apt-get update

echo "Installing build tools and libraries..."
sudo apt-get install -y build-essential libcurl4-openssl-dev nlohmann-json3-dev cmake git

echo "Checking for Crow (header-only)..."
if [ ! -d "../crow-src" ]; then
    echo "Fetching Crow v1.0.0 (header-only)..."
    git clone --depth=1 --branch v1.0+5 https://github.com/CrowCpp/Crow.git ../crow-src
else
    echo "Crow already exists in ../crow-src"
fi

echo "✓ Dependencies ready."
