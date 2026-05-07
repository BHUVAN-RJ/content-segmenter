"""Smarter fusion: union boundaries from all 3 detectors, label by majority vote.

Motivation: Justin's video stage-1 (chi-squared frame-to-frame histogram diff)
finds segment boundaries well even on videos where his stage-2 categorization
fails (test_002, test_004). Audio v1 and audio SSM also each contribute their
own boundary candidates. Pooling them produces a finer timeline, and we then
re-label each tiny segment by majority vote across the three detectors.

Algorithm:
  1. Parse boundary points from each predictor's segments (every "start" value).
  2. Take the sorted union, snapped to integer seconds.
  3. For each segment [b_i, b_{i+1}] in seconds:
       For every second t in the segment, count how many of the three detectors
       say non_content at t. Vote = (count >= MAJORITY_THRESHOLD).
       If the majority of seconds in the segment voted non_content, label the
       whole segment non_content; else content.
  4. Merge adjacent same-label segments. Drop non_content runs shorter than
     MIN_NONCONTENT_SECONDS to suppress flicker.
"""

import argparse
import json
from math import ceil


MAJORITY_THRESHOLD = 2  # at least this many detectors must agree at a second
MIN_NONCONTENT_SECONDS = 5


def label_at_second(segments, time_second):
    for segment in segments:
        if segment["start"] <= time_second < segment["end"]:
            return segment["label"]
    return "content"


def collect_boundary_seconds(pred_payload, total_duration_seconds):
    boundary_set = {0, int(round(total_duration_seconds))}
    for segment in pred_payload["segments"]:
        boundary_set.add(int(round(segment["start"])))
        boundary_set.add(int(round(segment["end"])))
    return boundary_set


def rasterize_non_content_flags(pred_payload, total_seconds):
    flags_per_second = []
    for time_second in range(total_seconds):
        label_value = label_at_second(pred_payload["segments"], time_second)
        flags_per_second.append(label_value == "non_content")
    return flags_per_second


def label_segment_by_majority(detector_flag_lists, segment_start, segment_end):
    voted_non_content_count = 0
    total_seconds_in_segment = 0
    flags_length = min(len(flags) for flags in detector_flag_lists)
    for time_second in range(segment_start, segment_end):
        if time_second >= flags_length:
            break
        agree_count = sum(int(flags[time_second]) for flags in detector_flag_lists)
        if agree_count >= MAJORITY_THRESHOLD:
            voted_non_content_count += 1
        total_seconds_in_segment += 1

    if total_seconds_in_segment == 0:
        return "content"
    fraction_non_content = voted_non_content_count / total_seconds_in_segment
    return "non_content" if fraction_non_content > 0.5 else "content"


def merge_adjacent_same_label(segments):
    if not segments:
        return []
    merged = [dict(segments[0])]
    for current in segments[1:]:
        if current["label"] == merged[-1]["label"]:
            merged[-1]["end"] = current["end"]
        else:
            merged.append(dict(current))
    return merged


def remove_short_noncontent_runs(segments, minimum_run_seconds):
    cleaned = []
    for segment in segments:
        run_length = segment["end"] - segment["start"]
        if segment["label"] == "non_content" and run_length < minimum_run_seconds:
            cleaned.append({**segment, "label": "content"})
        else:
            cleaned.append(dict(segment))
    return merge_adjacent_same_label(cleaned)


def fuse_smart(detector_path_list, output_path, video_filename_source_path):
    detector_payloads = []
    for detector_path in detector_path_list:
        with open(detector_path) as fh:
            detector_payloads.append(json.load(fh))

    total_duration_seconds = max(payload["duration_seconds"] for payload in detector_payloads)
    total_seconds_int = int(ceil(total_duration_seconds))

    detector_flag_lists = [
        rasterize_non_content_flags(payload, total_seconds_int)
        for payload in detector_payloads
    ]

    boundary_set = set()
    for payload in detector_payloads:
        boundary_set |= collect_boundary_seconds(payload, total_duration_seconds)
    sorted_boundaries = sorted(boundary_set)

    segmented_output = []
    for boundary_index in range(len(sorted_boundaries) - 1):
        segment_start_second = sorted_boundaries[boundary_index]
        segment_end_second = sorted_boundaries[boundary_index + 1]
        if segment_end_second <= segment_start_second:
            continue
        chosen_label = label_segment_by_majority(
            detector_flag_lists, segment_start_second, segment_end_second,
        )
        segmented_output.append({
            "start": float(segment_start_second),
            "end": float(segment_end_second),
            "label": chosen_label,
        })

    merged_segments = merge_adjacent_same_label(segmented_output)
    cleaned_segments = remove_short_noncontent_runs(merged_segments, MIN_NONCONTENT_SECONDS)

    with open(video_filename_source_path) as fh:
        first_payload = json.load(fh)
    fused_payload = {
        "video_filename": first_payload["video_filename"],
        "duration_seconds": total_duration_seconds,
        "segments": cleaned_segments,
    }
    with open(output_path, "w") as fh:
        json.dump(fused_payload, fh, indent=2)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--detector", action="append", required=True,
                        help="Path to a detector pred JSON; pass multiple times.")
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    fuse_smart(args.detector, args.output, args.detector[0])


if __name__ == "__main__":
    main()
