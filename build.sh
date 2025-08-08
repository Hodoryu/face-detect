#!/bin/bash

build_dir="build"

if [ ! -d "$build_dir" ]; then
    echo "Build directory doesn't exist. Creating..."
    mkdir "$build_dir"
else
    echo "Build directory already exists."
fi
rm build/* -rf
cd build
cmake -DCMAKE_BUILD_TYPE=Debug -DMXSDKPATH=/opt/mxn100/ -DCMAKE_INSTALL_PREFIX=/home/yiyu/metaxinferstreamlib/ -DCMAKE_CXX_STANDARD=17 ../
make -j24
make install