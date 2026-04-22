#pragma once

extern "C"
{
#include <libavutil/avutil.h>
#include <libavfilter/avfilter.h>
}

#include "Analyzer.hpp"

class Scdet : public Analyzer
{
public:
  Scdet(int width,
        int height,
        AVPixelFormat pixel_format,
        AVRational time_base,
        AVRational frame_rate,
        AVColorSpace color_space,
        AVColorRange color_range,
        AVAlphaMode alpha_mode,
        AVRational pixel_aspect);

  ~Scdet() override;

  bool process_frame(AVFrame *frame) override;

private:
  AVFilterGraph *filter_graph;
  AVFilterContext *buffersrc_filter_context;
  AVFilterContext *scdet_filter_context;
  AVFilterContext *buffersink_filter_context;
};
