extern "C"
{
#include <libavutil/avutil.h>
#include <libswscale/swscale.h>
}

#include <iostream>
#include <cstdint>

#include "LocalHistCmp.hpp"

using namespace std;

constexpr int BLOCKS_PER_DIM = 4;
constexpr double THRESHOLD = 100;

LocalHistCmp::LocalHistCmp(int width, int height, AVPixelFormat src_format, AVRational time_base) : time_base(time_base)
{
  sws_context = sws_getContext(width,
                               height,
                               src_format,
                               width,
                               height,
                               AV_PIX_FMT_GBRP,
                               SWS_BICUBIC,
                               nullptr,
                               nullptr,
                               nullptr);
}

LocalHistCmp::~LocalHistCmp()
{
  sws_freeContext(sws_context);

  if (prev_hists != nullptr)
  {
    for (int i = 0; i < BLOCKS_PER_DIM * BLOCKS_PER_DIM; i++)
    {
      for (int c = 0; c < 3; c++)
      {
        delete[] prev_hists[i][c];
      }
      delete[] prev_hists[i];
    }
    delete[] prev_hists;
  }
}

bool LocalHistCmp::process_frame(AVFrame *frame)
{
  AVFrame *gbr_frame = av_frame_alloc();

  sws_scale_frame(sws_context, gbr_frame, frame);

  int block_width = lroundf(ceilf(1.f * gbr_frame->width / BLOCKS_PER_DIM));
  int block_height = lroundf(ceilf(1.f * gbr_frame->height / BLOCKS_PER_DIM));
  unsigned long long hists[BLOCKS_PER_DIM * BLOCKS_PER_DIM][3][256]{};
  for (int i = 0; i < BLOCKS_PER_DIM; i++)
  {
    for (int j = 0; j < BLOCKS_PER_DIM; j++)
    {
      for (int c = 0; c < 3; c++)
      {
        for (int y = i * block_height; y < (i + 1) * block_height; y++)
        {
          for (int x = j * block_width; x < (j + 1) * block_width; x++)
          {
            if (y < 0 || y >= gbr_frame->height || x < 0 || x >= gbr_frame->width)
            {
              continue;
            }

            uint8_t value = gbr_frame->data[c][y * gbr_frame->linesize[c] + x];
            hists[i * BLOCKS_PER_DIM + j][c][value]++;
          }
        }
      }
    }
  }

  av_frame_free(&gbr_frame);

  bool is_scene_change = false;

  if (prev_hists == nullptr)
  {
    prev_hists = new unsigned long long **[BLOCKS_PER_DIM * BLOCKS_PER_DIM];
    for (int i = 0; i < BLOCKS_PER_DIM * BLOCKS_PER_DIM; i++)
    {
      prev_hists[i] = new unsigned long long *[3];
      for (int c = 0; c < 3; c++)
      {
        prev_hists[i][c] = new unsigned long long[256];
      }
    }
  }
  else
  {
    double score = 0;
    for (int i = 0; i < BLOCKS_PER_DIM * BLOCKS_PER_DIM; i++)
    {
      for (int c = 0; c < 3; c++)
      {
        for (int j = 0; j < 256; j++)
        {
          score += max(prev_hists[i][c][j], hists[i][c][j]) - min(prev_hists[i][c][j], hists[i][c][j]);
        }
      }
    }
    score /= BLOCKS_PER_DIM * BLOCKS_PER_DIM * 3 * 256;

    if (score > THRESHOLD)
    {
      double time = 1. * frame->pts * time_base.num / time_base.den;
      cout << "Score: " << score << ", time: " << time << endl;

      is_scene_change = true;
    }
  }

  for (int i = 0; i < BLOCKS_PER_DIM * BLOCKS_PER_DIM; i++)
  {
    for (int c = 0; c < 3; c++)
    {
      for (int j = 0; j < 256; j++)
      {
        prev_hists[i][c][j] = hists[i][c][j];
      }
    }
  }

  return is_scene_change;
}
