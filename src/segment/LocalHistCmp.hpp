#pragma once

extern "C"
{
#include <libavutil/avutil.h>
#include <libswscale/swscale.h>
}

#include "Analyzer.hpp"

class LocalHistCmp : public Analyzer
{
public:
  LocalHistCmp(int width, int height, AVPixelFormat src_format, AVRational time_base);

  ~LocalHistCmp() override;

  bool process_frame(AVFrame *frame) override;

private:
  SwsContext *sws_context;
  AVRational time_base;
  unsigned long long ***prev_hists = nullptr;
};
