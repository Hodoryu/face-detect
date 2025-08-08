if (POLICY CMP0048)
  cmake_policy(SET CMP0048 NEW)
endif (POLICY CMP0048)
CMAKE_MINIMUM_REQUIRED(VERSION 3.2)

SET(CMAKE_CXX_STANDARD 17)
PROJECT(facescore VERSION 1.0.0)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/)

AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/ SRC_LIST)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/common SRC_LIST)

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include/numcpp)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/common)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/lib)
SET(CPPHTTPLIB_USE_POLL)
SET(LIBS ${LIBS}
	#mis_source_engin
	mis_decoder_engin
	mis_dla_engin
	mis_encoder_engin
	mis_g2d_engin
	mis_cpu_engin
)

include_directories(${MXSDKPATH}/opencv/include/opencv4)
LINK_DIRECTORIES(${MXSDKPATH}/opencv/lib)
SET(LIBS  ${LIBS}
	-Wl,--start-group
	opencv_core
	opencv_imgproc
	opencv_imgcodecs
	opencv_video
	opencv_highgui
	opencv_freetype
	-Wl,--end-group
)

#LINK_DIRECTORIES(${MXSDKPATH}/ffmpeg/lib)
#
#SET(LIBS  ${LIBS}
#	-Wl,--start-group
#    avcodec
#	avdevice
#	avfilter
#	avformat
#	avutil
#	swresample
#	swscale
#	#davs2
#	#dav1d
#	#vpx
#	#SvtAv1Enc
#	#aom
#	#X11
#	freetype
#	#ass
#	#bz2
#	#lzma
#	#x264
#	#x265
#   -Wl,--end-group
#)


LINK_DIRECTORIES(${MXSDKPATH}/onnxruntime_macavx/lib)
SET(LIBS  ${LIBS}
  	maca-vx
	onnxruntime
)
LINK_DIRECTORIES(${MXSDKPATH}/lib)
SET(LIBS  ${LIBS}
	mxkw
	mxsdk
	mxc-runtime64
	#spdlog
)
SET(LIBS ${LIBS}
	pthread
	rt
    m
    dl
	z
	stdc++fs
)

add_executable(facescore  ${SRC_LIST})
TARGET_LINK_LIBRARIES(facescore 
	${LIBS})
install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_PREFIX}/facesrcore)
install(PROGRAMS ${CMAKE_CURRENT_SOURCE_DIR}/config.json DESTINATION ${CMAKE_INSTALL_PREFIX}/facesrcore)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/lib DESTINATION ${CMAKE_INSTALL_PREFIX}/facesrcore)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/models DESTINATION ${CMAKE_INSTALL_PREFIX}/facesrcore)
install(PROGRAMS ${CMAKE_CURRENT_SOURCE_DIR}/dockerdeploy/run.sh DESTINATION ${CMAKE_INSTALL_PREFIX}/facesrcore)
