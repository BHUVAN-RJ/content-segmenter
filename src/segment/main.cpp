extern "C"
{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

#include <filesystem>
#include <fstream>
#include <cstdint>

#include "Analyzer.hpp"
#include "Scdet.hpp"
#include "LocalHistCmp.hpp"

using namespace std;
using namespace filesystem;

int main(int argc, char *argv[])
{
  AVFormatContext *format_context = avformat_alloc_context();
  avformat_open_input(&format_context, argv[1], nullptr, nullptr);
  avformat_find_stream_info(format_context, nullptr);

  const AVCodec *codec;
  int video_stream_index = av_find_best_stream(format_context, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
  AVCodecContext *codec_context = avcodec_alloc_context3(codec);
  AVStream *video_stream = format_context->streams[video_stream_index];
  AVCodecParameters *codec_parameters = video_stream->codecpar;
  avcodec_parameters_to_context(codec_context, codec_parameters);
  avcodec_open2(codec_context, codec, nullptr);

  AVPacket *packet = av_packet_alloc();
  AVFrame *frame = av_frame_alloc();

  Analyzer *analyzer;
  if (strcmp(argv[2], "scdet") == 0)
  {
    analyzer = new Scdet(codec_context->width,
                         codec_context->height,
                         codec_context->pix_fmt,
                         video_stream->time_base,
                         codec_context->framerate,
                         codec_context->colorspace,
                         codec_context->color_range,
                         codec_context->alpha_mode,
                         codec_context->sample_aspect_ratio);
  }
  else if (strcmp(argv[2], "local_hist_cmp") == 0)
  {
    analyzer = new LocalHistCmp(codec_context->width, codec_context->height, codec_context->pix_fmt, video_stream->time_base);
  }

  vector<int64_t> segment_starts(1, 0);
  while (av_read_frame(format_context, packet) == 0)
  {
    if (packet->stream_index != video_stream_index)
    {
      continue;
    }

    avcodec_send_packet(codec_context, packet);
    while (avcodec_receive_frame(codec_context, frame) == 0)
    {
      int64_t segment_start = llround(1. * frame->pts * video_stream->time_base.num / video_stream->time_base.den);
      if (analyzer->process_frame(frame))
      {
        if (segment_start - segment_starts.back() <= 1)
        {
          segment_starts.back() = segment_start;
        }
        else
        {
          segment_starts.push_back(segment_start);
        }
      }
    }

    av_packet_unref(packet);
  }

  path video_path(argv[1]);
  path video_name = video_path.filename();
  ofstream video_seg_file(video_path.replace_extension("seg"));
  video_seg_file << "{\n";
  video_seg_file << "  name: " << video_name << ",\n";
  int64_t video_duration = llround(1. * video_stream->duration * video_stream->time_base.num / video_stream->time_base.den);
  video_seg_file << "  duration_seconds: " << video_duration << ",\n";
  video_seg_file << "  width: " << codec_context->width << ",\n";
  video_seg_file << "  height: " << codec_context->height << ",\n";
  if (segment_starts.size() == 0)
  {
    video_seg_file << "  segments: []\n";
  }
  else
  {
    video_seg_file << "  segments: [\n";
    for (int i = 0; i < segment_starts.size(); i++)
    {
      video_seg_file << "    {\n";
      int64_t segment_start = segment_starts[i];
      video_seg_file << "      start_seconds: " << segment_start << "\n";
      video_seg_file << "    }" << (i < segment_starts.size() - 1 ? ",\n" : "\n");
    }
    video_seg_file << "  ]\n";
  }
  video_seg_file << "}\n";
  video_seg_file.close();

  delete analyzer;

  av_frame_free(&frame);
  av_packet_free(&packet);

  avcodec_free_context(&codec_context);

  avformat_close_input(&format_context);
  avformat_free_context(format_context);
}
