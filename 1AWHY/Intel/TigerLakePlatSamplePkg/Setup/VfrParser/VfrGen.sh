#!/bin/bash

for var in $(cat $1)
do
    echo "Test Vfr Parser"
    echo $var
    Intel/TigerLakePlatSamplePkg/Setup/VfrParser/VfrParser $var -o$3 -i$2 -c
done
