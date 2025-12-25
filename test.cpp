#include "sherpa_kws.h"
#include <chrono>
#include <iostream>
#include <limits.h>
#include <alsa/asoundlib.h>

snd_pcm_t* OpenMicrophone(int sample_rate) {
  snd_pcm_t* handle = nullptr;

  int err = snd_pcm_open(&handle, "plughw:0,0", SND_PCM_STREAM_CAPTURE, 0);
  if (err < 0) {
    std::cerr << "snd_pcm_open failed: " << snd_strerror(err) << std::endl;
    return nullptr;
  }

  err = snd_pcm_set_params(
      handle,
      SND_PCM_FORMAT_S16_LE,     // 16bit PCM
      SND_PCM_ACCESS_RW_INTERLEAVED,
      1,                         // 单声道
      sample_rate,
      1,                         // 允许重采样
      500000                     // 0.5s latency
  );

  if (err < 0) {
    std::cerr << "snd_pcm_set_params failed: " << snd_strerror(err) << std::endl;
    snd_pcm_close(handle);
    return nullptr;
  }

  return handle;
}

int main() {
  constexpr int kSampleRate = 16000;
  constexpr int kFrameSize  = 32000;   // 10ms
  auto kws = SherpaKWS();
  std::string config = "/root/sherpa-onnx-kws/build/"; 
  kws.Init(config, true);
  snd_pcm_t* mic = OpenMicrophone(kSampleRate);
  if (!mic) return -1;

  std::vector<int16_t> pcm(kFrameSize);
  std::vector<float> samples(kFrameSize);

  std::cout << "Listening... Say your keyword\n";

  while (true) {
    int n = snd_pcm_readi(mic, pcm.data(), kFrameSize);
    if (n < 0) {
      snd_pcm_prepare(mic);
      continue;
    }

    // int16 -> float
    for (int i = 0; i < n; ++i) {
      samples[i] = pcm[i] / 32768.0f;
    }

    kws.GetKeyWord(samples);
  }

  snd_pcm_close(mic);
  return 0;
}
