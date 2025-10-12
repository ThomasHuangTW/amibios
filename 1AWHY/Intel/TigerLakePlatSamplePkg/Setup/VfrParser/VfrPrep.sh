#!/bin/bash

echo VfrPrep.sh 
echo Param1 = $1
echo Param2 = $2
echo DSC_SIPKG_FEATURE_BUILD_OPTIONS = $DSC_SIPKG_FEATURE_BUILD_OPTIONS
echo VFR_BUILD_OPTIONS = $VFR_BUILD_OPTIONS

VFR_RULEFILE=$1
VFR_DIR=Build/RCSetup
VFR_PREPROCESSOR_PATH=Intel/TigerLakePlatSamplePkg/Setup/VfrParser/

if [ ! -d "$VFR_DIR" ]; then
    mkdir -p $VFR_DIR
    cp -r Intel/TigerLakePlatSamplePkg/Setup/* $VFR_DIR/
    cp Build/Token.h $VFR_DIR/
fi

for i in $(cat $2 | awk -F'/' '{print $NF}' | awk -F'.' '{print $1}')
do 
    echo "$i"
    $VFR_PREPROCESSOR_PATH/VfrPreprocessor $VFR_RULEFILE $VFR_DIR/$i.hfr    
    gcc -x c -E -P -include Build/Token.h $VFR_BUILD_OPTIONS $DSC_SIPKG_FEATURE_BUILD_OPTIONS $VFR_DIR/$i.hfrtg > $VFR_DIR/$i.iii
    $VFR_PREPROCESSOR_PATH/VfrPreprocessor -D $VFR_DIR/$i.iii
    echo $VFR_DIR/$i.hfr >> Build/listOfVfi_Prep.txt
done

