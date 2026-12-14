SHELL := /bin/bash
.DELETE_ON_ERROR:
CXX := clang++
SDK := $(shell xcrun --sdk macosx --show-sdk-path)
CXXFLAGS := -std=c++17 -O3 -isysroot "$(SDK)"
KNOCK_FILE ?= /Applications/iMovie.app/Contents/Resources/iMovie Sound Effects/Door Knock.mp3
MUX := -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -ar 48000 -b:a 224k -movflags +faststart -t 20
FFMPEG := ffmpeg -v error -y

.PHONY: all typewriter knocks draft
all: typewriter knocks
typewriter: outputs/Munier-Typewriter.mp4
knocks: outputs/Munier-Door-Knocks.mp4

work outputs:
	mkdir -p $@

work/type: src/type.mm | work
	$(CXX) $(CXXFLAGS) -fobjc-arc -framework Foundation -framework CoreText -framework CoreGraphics $< -o $@

work/render: src/render.cpp | work
	$(CXX) $(CXXFLAGS) $< -o $@

work/letters.stamp: work/type
	./work/type
	touch $@

draft: work/letters.stamp work/render
	./work/render --draft

work/video.mp4: work/letters.stamp work/render assets/beats.txt Makefile
	set -o pipefail; ./work/render | $(FFMPEG) -f rawvideo -pix_fmt rgb24 -s 1080x1920 -framerate 30 -i pipe:0 \
	    -vf 'scale=out_color_matrix=bt709:flags=bicubic,format=yuv420p' \
	    -color_primaries bt709 -colorspace bt709 -color_trc bt709 \
	    -c:v libx264 -crf 16 -preset medium -g 60 -force_key_frames 19 \
	    -metadata title='মুনীর চৌধুরী · শহীদ বুদ্ধিজীবী দিবস' $@

work/optima-mix.wav: assets/optima.m4a Makefile | work
	$(FFMPEG) -i $< -vn -af 'aresample=48000,atrim=end=7.93,asetpts=PTS-STARTPTS,afade=t=in:d=0.03,afade=t=out:st=7.845:d=0.085,volume=-4dB,apad=whole_dur=8,atrim=end=8,aloop=loop=-1:size=384000,atrim=end=18.93,afade=t=out:st=18.845:d=0.085,apad=whole_dur=20,atrim=end=20' -ar 48000 -c:a pcm_s24le $@

work/door-mix.wav: src/knocking.py | work
	python3 $< "$(KNOCK_FILE)"

outputs/Munier-Typewriter.mp4: work/video.mp4 work/optima-mix.wav | outputs
	$(FFMPEG) -i $< -i work/optima-mix.wav $(MUX) $@

outputs/Munier-Door-Knocks.mp4: work/video.mp4 work/door-mix.wav | outputs
	$(FFMPEG) -i $< -i work/door-mix.wav -af 'volume=3dB,alimiter=limit=0.74:level=0:attack=2.5:release=45:latency=1' $(MUX) $@
