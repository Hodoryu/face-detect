设置环境变量
export LD_LIBRARY_PATH=/xxx/lib/:$LD_LIBRARY_PATH

/xxx/lib/  为可执行程序上一级的 lib 库



./facescore ./face_imgs_more_score_resize/ ./models/FaceDetector_320_int8_preprocess.onnx ./models/face_pose_int8_preprocess.onnx ./models/model_int8_preprocess.onnx 0  xxx.csv

./face_imgs_more_score_resize/ 图片文件路径
3个模型
./models/FaceDetector_320_int8_preprocess.onnx ./models/face_pose_int8_preprocess.onnx ./models/model_int8_preprocess.onnx
0 表示不循环读文件 1 循环读文件
xxx.csv 结果存储 csv文件， 如果不带这个参数  则不存储

编译：
执行build.sh，设置好库对应的路径
