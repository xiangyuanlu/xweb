#!/bin/sh
MODULE_BUILD="build"
MODULE_UTIL="util"
MODULE_LIB="lib"
MODULE_3RD_PARTY="third_party"
MODULE_TEMPLATE="template"
MODULE_PUBLISHER="publisher"
MODULE_PARSER="parser"
MODULE_SYSWATCH="syswatch"
MODULE_XTEMPLATE="xtemplate"
MODULE_XWEB="xweb"
MODULE_XBOARD="xboard"
MODULE_DIGITAL="digital"
MODULE_MODBUS="modbus"
MODULE_LECS="lecs"
MODULE_RESOURCE="resource"
MODULE_SANTAK="santak"
MODULE_ACTIONS="actions"
MODULE_CONVERTER="converter"
MODULE_PROTOCOL="protocol"
MODULE_COMMON="common"
MODULE_SNMP="snmp"
MODULE_TRANSFER="transfer"
MODULE_XBROKER_V2="xbroker.v2"
BASE_DIR="/root/AU_C02/"
PROJECT_DIR="/root/AU_C02/src/"
GIT_PULL="git pull"
GIT_CLONE="git clone git@git.yanfa.xbrother.com:board/"
GIT_FIX=".git"
PUBLISH_DIR="/root/AU_C02/release/"
GO_DIR="/root/go/src/"
GIT_CLONE_XBROKER_V2="git clone git@git.yanfa.xbrother.com:jk-backend/xbroker.v2.git"

if [ ! -d ${PROJECT_DIR} ]; then mkdir -p ${PROJECT_DIR}; fi
if [ -d ${PUBLISH_DIR} ]; then rm -rf ${PUBLISH_DIR}; fi
mkdir -p ${PUBLISH_DIR}


if [ -d ${PROJECT_DIR}${MODULE_BUILD} ]; then cd ${PROJECT_DIR}${MODULE_BUILD} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_BUILD}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_UTIL} ]; then cd ${PROJECT_DIR}${MODULE_UTIL} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_UTIL}${GIT_FIX}`; fi
#if [ -d ${PROJECT_DIR}${MODULE_LIB} ]; then cd ${PROJECT_DIR}${MODULE_LIB} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_LIB}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_3RD_PARTY} ]; then cd ${PROJECT_DIR}${MODULE_3RD_PARTY} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_3RD_PARTY}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_TEMPLATE} ]; then cd ${PROJECT_DIR}${MODULE_TEMPLATE} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_TEMPLATE}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_PUBLISHER} ]; then cd ${PROJECT_DIR}${MODULE_PUBLISHER} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_PUBLISHER}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_PARSER} ]; then cd ${PROJECT_DIR}${MODULE_PARSER} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_PARSER}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_DIGITAL} ]; then cd ${PROJECT_DIR}${MODULE_DIGITAL} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_DIGITAL}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_MODBUS} ]; then cd ${PROJECT_DIR}${MODULE_MODBUS} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_MODBUS}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_LECS} ]; then cd ${PROJECT_DIR}${MODULE_LECS} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_LECS}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_RESOURCE} ]; then cd ${PROJECT_DIR}${MODULE_RESOURCE} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_RESOURCE}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_SANTAK} ]; then cd ${PROJECT_DIR}${MODULE_SANTAK} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_SANTAK}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_ACTIONS} ]; then cd ${PROJECT_DIR}${MODULE_ACTIONS} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_ACTIONS}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_CONVERTER} ]; then cd ${PROJECT_DIR}${MODULE_CONVERTER} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_CONVERTER}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_PROTOCOL} ]; then cd ${PROJECT_DIR}${MODULE_PROTOCOL} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_PROTOCOL}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_TRANSFER} ]; then cd ${PROJECT_DIR}${MODULE_TRANSFER} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_TRANSFER}${GIT_FIX}`; fi
#if [ -d ${PROJECT_DIR}${MODULE_COMMON} ]; then cd ${PROJECT_DIR}${MODULE_COMMON} && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_COMMON}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_XWEB} ]; then cd ${PROJECT_DIR}${MODULE_XWEB} && git checkout master && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_XWEB}${GIT_FIX}`; fi
#if [ -d ${PROJECT_DIR}${MODULE_XBOARD} ]; then cd ${PROJECT_DIR}${MODULE_XBOARD} && git checkout master && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_XBOARD}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_SYSWATCH} ]; then cd ${PROJECT_DIR}${MODULE_SYSWATCH} && git checkout master && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_SYSWATCH}${GIT_FIX}`; fi
if [ -d ${PROJECT_DIR}${MODULE_XTEMPLATE} ]; then cd ${PROJECT_DIR}${MODULE_XTEMPLATE} && git checkout master && git pull; else cd ${PROJECT_DIR} && `${GIT_CLONE}${MODULE_XTEMPLATE}${GIT_FIX}`; fi
if [ -d ${GO_DIR}${MODULE_XBROKER_V2} ]; then cd ${GO_DIR}${MODULE_XBROKER_V2} && git checkout master && git pull; else cd ${GO_DIR} && `${GIT_CLONE_XBROKER_V2}`; fi

#build xweb
echo "now build xweb"
REV_LIST="";
TAG_VERSION=""
cd ${PROJECT_DIR}${MODULE_XWEB}
REV_LIST=`git rev-list --tags --max-count=1` && TAG_VERSION=`git describe --tags ${REV_LIST}` && git checkout ${TAG_VERSION}; 
echo "start make xweb tag:"${TAG_VERSION}
make clean && make
mkdir -p ${PUBLISH_DIR}${MODULE_XWEB}
echo "start copy xweb"
cp -p ${PROJECT_DIR}${MODULE_XWEB}/xweb ${PUBLISH_DIR}${MODULE_XWEB}; cp -rp ${PROJECT_DIR}${MODULE_XWEB}/config ${PUBLISH_DIR}${MODULE_XWEB}; cp -rp ${PROJECT_DIR}${MODULE_XWEB}/web_frontend ${PUBLISH_DIR}${MODULE_XWEB}

#build xboard
echo "now build xboard"
cd ${PROJECT_DIR}${MODULE_XBOARD}
#REV_LIST=`git rev-list --tags --max-count=1` && TAG_VERSION=`git describe --tags ${REV_LIST}` && git checkout ${TAG_VERSION}; 
#echo "xboard tag:"${TAG_VERSION}
make clean && make
cd ${PROJECT_DIR}${MODULE_XBOARD}/build/
mkdir -p ${PUBLISH_DIR}${MODULE_XBOARD}/bin;
cd ${PROJECT_DIR}${MODULE_XBOARD}; cp -p xboard ${PUBLISH_DIR}${MODULE_XBOARD}/bin; cp -rp config ${PUBLISH_DIR}${MODULE_XBOARD}; 

#build syswatch
cd ${PROJECT_DIR}${MODULE_SYSWATCH}
REV_LIST=`git rev-list --tags --max-count=1` && TAG_VERSION=`git describe --tags ${REV_LIST}` && git checkout ${TAG_VERSION};
echo "syswatch tag:"${TAG_VERSION}
rm CMakeCache.txt; cmake -DCMAKE_TOOLCHAIN_FILE=../build/toolchain.cmake .; make
mkdir -p ${PUBLISH_DIR}${MODULE_SYSWATCH}
cd ${PROJECT_DIR}${MODULE_SYSWATCH}; cp -p syswatch config.ini ${PUBLISH_DIR}${MODULE_SYSWATCH}; 

#build xbroker.v2
REV_LIST="";
TAG_VERSION=""
cd ${GO_DIR}${MODULE_XBROKER_V2}
REV_LIST=`git rev-list --tags --max-count=1` && TAG_VERSION=`git describe --tags ${REV_LIST}` && git checkout ${TAG_VERSION}; 
echo "start make xweb tag:"${TAG_VERSION}
cd ${GO_DIR}${MODULE_XBROKER_V2}/module/xnorth/cmd/xbroker.lite; sh make.sh
mkdir -p ${PUBLISH_DIR}${MODULE_XBROKER_V2}/src/xbroker.v2/etc
cd ${GO_DIR}${MODULE_XBROKER_V2}/module/xnorth/cmd/xbroker.lite
echo "start copy xbroker.v2"
cp -p xbroker.lite ${PUBLISH_DIR}${MODULE_XBROKER_V2};
cp -rp etc ${PUBLISH_DIR}${MODULE_XBROKER_V2}

#cp xtemplate
echo "now copy xtemplate"
cp -rp ${PROJECT_DIR}${MODULE_XTEMPLATE} ${PUBLISH_DIR}
rm -rf ${PUBLISH_DIR}${MODULE_XTEMPLATE}/.git

#pack tar.gz
echo "now pack"
tar -czf ${BASE_DIR}release.tgz ${PUBLISH_DIR} 

