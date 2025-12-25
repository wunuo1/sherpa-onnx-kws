// sherpa-onnx/csrc/sherpa-onnx-keyword-spotter.cc
//
// Copyright (c)  2023-2024  Xiaomi Corporation

#include <stdio.h>

#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <unistd.h>

#include "sherpa-onnx/csrc/keyword-spotter.h"
#include "sherpa-onnx/csrc/online-stream.h"
#include "sherpa-onnx/csrc/parse-options.h"
#include "sherpa-onnx/csrc/wave-reader.h"

typedef struct {
  std::unique_ptr<sherpa_onnx::OnlineStream> online_stream;
  std::string filename;
} Stream;

static inline std::string GetProgramPath() {
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    if (count != -1) {
        return std::string(result, count);
    }
    return "";
}

class SherpaKWS{
public:
  SherpaKWS(){}
  ~SherpaKWS(){}
  inline void Init(std::string &config_path, bool use_int8){
    const char *kUsageMessage = R"usage(
      Usage:

      (1) Streaming transducer

      ./bin/sherpa-onnx-keyword-spotter \
          --tokens=/path/to/tokens.txt \
          --encoder=/path/to/encoder.onnx \
          --decoder=/path/to/decoder.onnx \
          --joiner=/path/to/joiner.onnx \
          --provider=cpu \
          --num-threads=2 \
          --keywords-file=keywords.txt \
          /path/to/foo.wav [bar.wav foobar.wav ...]

      Note: It supports decoding multiple files in batches

      Default value for num_threads is 2.
      Valid values for provider: cpu (default), cuda, coreml.
      foo.wav should be of single channel, 16-bit PCM encoded wave file; its
      sampling rate can be arbitrary and does not need to be 16kHz.

      Please refer to
      https://k2-fsa.github.io/sherpa/onnx/pretrained_models/index.html
      for a list of pre-trained models to download.
      )usage";

    sherpa_onnx::ParseOptions po(kUsageMessage);
    sherpa_onnx::KeywordSpotterConfig config;

    std::string i8_suffix = "";
    if (use_int8 == true){
      std::string i8_suffix = ".int8";
    }
    std::string name = GetProgramPath();
    std::vector<std::string> args = {
        name,
        "--encoder=" + config_path + "sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/encoder-epoch-12-avg-2-chunk-16-left-64" + i8_suffix + ".onnx",
        "--decoder=" + config_path + "sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/decoder-epoch-12-avg-2-chunk-16-left-64" + i8_suffix + ".onnx",
        "--joiner=" + config_path + "sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/joiner-epoch-12-avg-2-chunk-16-left-64" + i8_suffix + ".onnx",
        "--tokens=" + config_path + "sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/tokens.txt",
        "--keywords-file=" + config_path + "sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/keywords.txt",
        ""
    };
    
    std::vector<char*> argv2;
    for (auto& s : args) {
        argv2.push_back(const_cast<char*>(s.c_str()));
    }
    int argc2 = static_cast<int>(argv2.size());
    config.Register(&po);
    
    po.Read(argc2, argv2.data());
    if (po.NumArgs() < 1) {
      po.PrintUsage();
      exit(EXIT_FAILURE);
    }

    fprintf(stderr, "%s\n", config.ToString().c_str());

    if (!config.Validate()) {
      fprintf(stderr, "Errors in config!\n");
    }
    
    keyword_spotter_ptr_ = std::make_unique<sherpa_onnx::KeywordSpotter>(config);
  }

  inline bool GetKeyWord(std::vector<float> &samples){
    int32_t sampling_rate = 16000;

    bool is_ok = false;
    std::string wav_filename = "/root/record1.wav";
    // const std::vector<float> samples =
    //     sherpa_onnx::ReadWave(wav_filename, &sampling_rate, &is_ok);

    auto begin = std::chrono::steady_clock::now();

    auto s = keyword_spotter_ptr_->CreateStream();
    s->AcceptWaveform(sampling_rate, samples.data(), samples.size());

    std::vector<float> tail_paddings(static_cast<int>(0.8 * sampling_rate));
    // Note: We can call AcceptWaveform() multiple times.
    s->AcceptWaveform(sampling_rate, tail_paddings.data(),
                      tail_paddings.size());

    s->InputFinished();

    while (keyword_spotter_ptr_->IsReady(s.get())) {
      keyword_spotter_ptr_->DecodeStream(s.get());

      auto r = keyword_spotter_ptr_->GetResult(s.get());
      if (!r.keyword.empty()) {
        keyword_spotter_ptr_->Reset(s.get());

        fprintf(stderr, "%s\n%s\n\n", 
                r.AsJsonString().c_str());
      }
    }

    auto end = std::chrono::steady_clock::now();

    float duration = samples.size() / static_cast<float>(sampling_rate);

    float elapsed_seconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - begin)
            .count() /
        1000.;
    float rtf = elapsed_seconds / duration;
    // fprintf(stderr, "Number of threads: %d\n", config.model_config.num_threads);
    fprintf(stderr, "Audio duration: %.3f s\n", duration);
    fprintf(stderr, "Elapsed seconds: %.3f\n", elapsed_seconds);
    fprintf(stderr, "RTF = %.3f/%.3f = %.3f\n", elapsed_seconds, duration, rtf);
  }
private:
  std::unique_ptr<sherpa_onnx::KeywordSpotter> keyword_spotter_ptr_;
};