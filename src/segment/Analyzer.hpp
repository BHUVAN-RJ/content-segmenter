#pragma once

extern "C"
{
#include <libavutil/avutil.h>
}

class Analyzer
{
public:
  virtual ~Analyzer() {}

  virtual bool process_frame(AVFrame *frame) = 0;
};
