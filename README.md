### 1. 下拉代码
```
git clone https://github.com/k2-fsa/sherpa-onnx.git
```
### 2. 编译sherpa-onnx
```
cd sherpa-onnx
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j6
```
### 3. 下载模型
```
cd /path/to/sherpa-onnx
wget https://github.com/k2-fsa/sherpa-onnx/releases/download/kws-models/sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01.tar.bz2
tar xf sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01.tar.bz2
rm sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01.tar.bz2
ls -lh sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01
```
```
#支持关键词修改，keywords_raw.txt为原生关键词，keywords.txt为生成的文件
#更具体内容请查看https://k2-fsa.github.io/sherpa/onnx/kws/index.html
pip install sherpa-onnx
sherpa-onnx-cli text2token \
  --tokens sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/tokens.txt \
  --tokens-type ppinyin \
  keywords_raw.txt keywords.txt
```
### 4. 编译
```
pip install sentencepiece
pip install pypinyin
cd sherpa-onnx-kws
ln -s path_of_sherpa-onnx .
mkdir build
cd build
#更改test.cpp的config_path_路径为实际路径
cmake ..
make -j6
```
### 5. 运行
```
#运行前请确认 arecord -D plughw:0,0 -c 1 -r 16000 -f S16_LE -t wav -d 5 record1.wav能够正常采集音频
#设置test.cpp中config（sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01的路径）
#该案例会持续采集两秒音频用于关键词检测（你好地瓜，地瓜你好，地瓜地瓜，开始对话，结束对话，拜拜，再见）
./test_demo
```
