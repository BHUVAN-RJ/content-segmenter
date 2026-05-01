#pragma once

extern "C"
{
#include <libavutil/avutil.h>
#include <libswscale/swscale.h>
}

#include "Analyzer.hpp"

constexpr int BLOCKS_PER_DIM = 4;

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

  double chi_squared_test(unsigned long long ***e, unsigned long long o[BLOCKS_PER_DIM * BLOCKS_PER_DIM][3][256]);
};
