#!/bin/bash
set -e
ECHO=/bin/echo
CUR_HOME=$(dirname $0)
if [ ${CUR_HOME:0:1} == \. ]
then
    CUR_HOME=${CUR_HOME/\./$(pwd)}
fi
mxsdkpath="/opt/mxn100"
macartpath=""
if [ "$mxsdkpath" != "" ];then
#ln -s ${mxsdkpath}/mxffmpeg/thirdparty/libdavs2-1.16.0/lib/libdavs2.so ${mxsdkpath}/mxffmpeg/thirdparty/libdavs2-1.16.0/lib/libdavs2.so.
export LD_LIBRARY_PATH=${mxsdkpath}/lib:${mxsdkpath}/ffmpeg/lib:${mxsdkpath}/ffmpeg/thirdparty/libdavs2-1.6.0/lib:${mxsdkpath}/ffmpeg/thirdparty/lib/:${mxsdkpath}/mxcv/lib:${mxsdkpath}/mxcv/lib64:${mxsdkpath}/mxcv/lib64:${mxsdkpath}/opencv/lib:${mxsdkpath}/opencv/lib64:$LD_LIBRARY_PATH
fi
if [ "$macartpath" != "" ];then
export LD_LIBRARY_PATH=${macartpath}/lib:$LD_LIBRARY_PATH
else
export LD_LIBRARY_PATH=${mxsdkpath}/onnxruntime_macavx/lib:$LD_LIBRARY_PATH
fi
export LD_LIBRARY_PATH=/opt/mxn100/facedetect/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=${CUR_HOME}/lib:$LD_LIBRARY_PATH
export MXSDK_LOG_LEVEL=0
export MXC_LOG_LEVEL=1
export MXKW_LOG_LEVEL=0
export MACART_LOG_LEVEL=0
export VIV_VX_ENABLE_NN_SMALL_BATCH_PHASE1=0
export MACART_MAX_BATCH_SIZE=64
export MXSDK_COROUTINE_SCHEDULER_NUM=4
export MACART_EXECUTE_STREAM_NUM=64
export MXC_SDMA_QUEUE_NUMBER=8
export SPDLOG_LEVEL=info
#export VPU_DEBUG_LEVEL=6
#export VIVANTE_SDK_DIR=/home/lgao/macavx_test/release_onnxruntime/x86_64_linux_static
ulimit -n 65535
ulimit -c unlimited
./facescore  ./models/image_quality_model/hyperiqa_int8_preprocess.onnx ./models/FaceDetector_320_int8_preprocess.onnx  ./models/model_int8_preprocess.onnx  ./models/plate_recognition_model/plate_detection_int8_preprocess.onnx ./models/plate_recognition_model/plate_recognition_int8_preprocess.onnx ./config.json 
exit 0