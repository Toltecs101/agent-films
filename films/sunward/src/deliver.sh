#!/bin/bash
# Build the clean master in independent, resumable 4-second parts.
set -euo pipefail
mkdir -p renders
bash prepare.sh
if [ ! -s score.wav ]; then python3 score.py;fi
for PART in $(seq 0 11); do
 OUT=$(printf 'renders/%02d.mp4' "$PART")
 [ ! -f "$OUT" ] || continue
 echo "Starting part $PART" >&2
 ./movie 1620 $((PART*240)) 240 60 | ffmpeg -hide_banner -loglevel error -nostdin -y -f rawvideo -framerate 60 -s 1620x2025 -pix_fmt rgb24 -i - -filter_threads 2 -vf 'scale=1080:1350:flags=lanczos+accurate_rnd:out_color_matrix=bt709,format=yuv420p' -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:v libx264 -profile:v high -preset veryfast -crf 16 -threads 5 -x264-params keyint=120 -an renders/temp.mp4
 [ "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 renders/temp.mp4)" = "240" ]
 mv renders/temp.mp4 "$OUT"
done
for N in $(seq 0 11); do printf "file '%02d.mp4'\n" "$N"; done > renders/list.txt
ffmpeg -nostdin -loglevel error -y -f concat -safe 0 -i renders/list.txt -i score.wav -map 0:v -map 1:a -c:v copy -video_track_timescale 15360 -c:a aac -ar 48000 -b:a 320k -movflags +faststart Sunward.mp4
ffmpeg -nostdin -y -loglevel error -i Sunward.mp4 -vf 'fps=30,scale=720:900:flags=lanczos' -pix_fmt yuv420p -c:v libx264 -profile:v high -crf 21 -maxrate 4250k -bufsize 6600k -preset fast -threads 7 -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:a aac -b:a 192k -movflags +faststart Sunward-Mobile.mp4
