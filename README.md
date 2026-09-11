# content-segmenter

Auto chapters for long form video. Given a video with ads spliced into the main
programme, it produces a per second labelling of every region as content or non
content, then plays the video back in a desktop player that lets you skip the
non content.

Built for USC CSCI 576 (Multimedia Systems) as a team project, with the video
side, the audio side, and the player developed in parallel and fused into one
pipeline.

## Approach

The problem is multimodal, so the pipeline runs three independent detectors and
fuses them.

**Video, C++.** Each frame is split into an 8x8 block grid and a per block, per
channel colour histogram is accumulated. Consecutive frames are compared with a
chi squared score to find shot boundaries, with a one second guard so rapid cuts
do not over fragment the timeline. Each resulting segment is then compared
against the whole video mean histogram: segments that are visually anomalous
relative to the modal appearance of the programme are labelled non content.

**Audio v1, Python.** Decodes to 16 kHz mono and computes per second features
with librosa: RMS, spectral centroid, spectral flatness, zero crossing rate, and
13 MFCCs. Three sub detectors run on those features, a silence detector with a
percentile based noise floor, a music versus speech heuristic, and an MFCC
discontinuity detector. Recall first by design, since the downstream fusion
filters false positives.

**Audio SSM, Python.** Builds a Foote self similarity matrix over the per window
MFCC and spectral features, detects novelty peaks with a checkerboard kernel at
30s half width, and clusters the regions with KMeans. Averaging over a multi
second window means transient acoustic events wash out and only multi minute
regime changes survive, which is what an ad break actually is.

**Fusion.** Video boundaries are precise when they fire, and audio is what
rescues the misses, so the first rule was `video OR (audio_v1 AND audio_ssm)`.
Requiring both audio detectors to agree makes the rescue high precision.
`fuse_smart.py` refines this further.

## Evaluation

Five roughly 24 minute videos with ground truth ad boundaries in
`video_info/ground/`. `compare.py` rasterises prediction and truth into one
second bins and reports precision, recall, F1, IoU, and a boundary F1 within a
2s tolerance, with non content as the positive class.

On test_001 the fused pipeline reached F1 0.842 at 0.939 recall, catching all
three ad breaks, including one the video pipeline missed entirely and the audio
agreement rule recovered.

`report.md` documents each component, the design reasoning, the per video
results, and the failure modes.

## Player

A Qt6 desktop player loads the `.seg` file next to the video and draws the
segmentation on a timeline bar, so non content regions are visible and
skippable. Built with CMake for Windows, macOS, and Linux.

## Running it

```bash
./run_pipeline.sh <video.mp4> [output_dir]
```

That drives the whole chain: video segmenter, both audio pipelines, the fusion
step, and the conversion back to a `.seg` file the player reads. Intermediate
artifacts land in `video_info/pred/<stem>/`.

Build the player with CMake, which needs Qt6 Widgets, Multimedia, and
MultimediaWidgets.

## Stack

C++17, Qt6, CMake, Python, librosa, scikit-learn, NumPy.
