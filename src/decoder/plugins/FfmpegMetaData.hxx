// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#ifndef MPD_FFMPEG_METADATA_HXX
#define MPD_FFMPEG_METADATA_HXX

struct AVDictionary;
class TagHandler;

void
FfmpegScanDictionary(AVDictionary *dict, TagHandler &handler) noexcept;

void
ScanCommentForMildredSongidTags(const char *comment, TagHandler &handler);

void
ScanCommentForMildredUUIDTags(const char *comment, TagHandler &handler);

void
ScanCommentForMildredTags(const char *comment, TagHandler &handler);

#endif
