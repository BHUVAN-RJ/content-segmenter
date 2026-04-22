extern "C"
{
#include <libavutil/avutil.h>
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersrc.h>
#include <libavfilter/buffersink.h>
}

#include <sstream>

#include "Scdet.hpp"

using namespace std;

constexpr float THRESHOLD = 30;

Scdet::Scdet(int width,
             int height,
             AVPixelFormat pixel_format,
             AVRational time_base,
             AVRational frame_rate,
             AVColorSpace color_space,
             AVColorRange color_range,
             AVAlphaMode alpha_mode,
             AVRational pixel_aspect)
{
  filter_graph = avfilter_graph_alloc();
  const AVFilter *buffersrc_filter = avfilter_get_by_name("buffer");
  const AVFilter *scdet_filter = avfilter_get_by_name("scdet");
  const AVFilter *buffersink_filter = avfilter_get_by_name("buffersink");
  ostringstream buffersrc_filter_args;
  buffersrc_filter_args << "width=" << width << ":"
                        << "height=" << height << ":"
                        << "pix_fmt=" << pixel_format << ":"
                        << "time_base=" << time_base.num << "/" << time_base.den << ":"
                        << "frame_rate=" << frame_rate.num << "/" << frame_rate.den << ":"
                        << "colorspace=" << color_space << ":"
                        << "range=" << color_range << ":"
                        << "alpha_mode=" << alpha_mode << ":"
                        << "pixel_aspect=" << pixel_aspect.num << "/" << pixel_aspect.den;
  avfilter_graph_create_filter(&buffersrc_filter_context, buffersrc_filter, "buffersrc", buffersrc_filter_args.str().c_str(), nullptr, filter_graph);
  ostringstream scdet_filter_args;
  scdet_filter_args << "threshold=" << THRESHOLD << ":"
                    << "sc_pass=1";
  avfilter_graph_create_filter(&scdet_filter_context, scdet_filter, "scdet", scdet_filter_args.str().c_str(), nullptr, filter_graph);
  AVPixelFormat pixel_formats[]{pixel_format};
  avfilter_graph_create_filter(&buffersink_filter_context, buffersink_filter, "buffersink", nullptr, pixel_formats, filter_graph);
  avfilter_link(buffersrc_filter_context, 0, scdet_filter_context, 0);
  avfilter_link(scdet_filter_context, 0, buffersink_filter_context, 0);
  avfilter_graph_config(filter_graph, nullptr);
}

Scdet::~Scdet()
{
  avfilter_free(buffersink_filter_context);
  avfilter_free(scdet_filter_context);
  avfilter_free(buffersrc_filter_context);
  avfilter_graph_free(&filter_graph);
}

bool Scdet::process_frame(AVFrame *frame)
{
  bool is_scene_change = false;

  AVFrame *processed_frame = av_frame_alloc();

  if (av_buffersrc_add_frame(buffersrc_filter_context, frame) == 0)
  {
    if (av_buffersink_get_frame(buffersink_filter_context, processed_frame) >= 0)
    {
      is_scene_change = true;
    }
  }

  av_frame_free(&processed_frame);

  return is_scene_change;
}
