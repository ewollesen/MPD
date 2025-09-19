// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

/* necessary because libavutil/common.h uses UINT64_C */
#define __STDC_CONSTANT_MACROS

#include "FfmpegMetaData.hxx"
#include "tag/Names.hxx"
#include "tag/Table.hxx"
#include "tag/Handler.hxx"
#include "tag/Id3MusicBrainz.hxx"

extern "C" {
#include <cstring>
#include <libavutil/dict.h>
#include <regex.h>
}

/**
 * FFmpeg specific tag name mappings, as supported by
 * libavformat/id3v2.c, libavformat/mov.c and others.
 */
static constexpr struct tag_table ffmpeg_tags[] = {
	/* from libavformat/id3v2.c, libavformat/mov.c */
	{ "album_artist", TAG_ALBUM_ARTIST },

	/* from libavformat/id3v2.c */
	{ "album-sort", TAG_ALBUM_SORT },
	{ "artist-sort", TAG_ARTIST_SORT },
	{ "title-sort", TAG_TITLE_SORT},

	/* from libavformat/mov.c */
	{ "sort_album_artist", TAG_ALBUM_ARTIST_SORT },
	{ "sort_album", TAG_ALBUM_SORT },
	{ "sort_artist", TAG_ARTIST_SORT },
	{ "sort_name", TAG_TITLE_SORT },

	/* sentinel */
	{ nullptr, TAG_NUM_OF_ITEM_TYPES }
};

static void
FfmpegScanTag(TagType type,
	      AVDictionary *m, const char *name,
	      TagHandler &handler) noexcept
{
	AVDictionaryEntry *mt = nullptr;

	while ((mt = av_dict_get(m, name, mt, 0)) != nullptr)
		handler.OnTag(type, mt->value);
}

#define STR_SIZE 256
#define REGEX_MATCHES_MAX 2

void ScanCommentForMildredSongidTags(const char *comment, TagHandler &handler) {
	const char *pat = "Mildred Songid: \\([a-fA-F0-9-]*\\)";
	regex_t re;
	regmatch_t pmatch[REGEX_MATCHES_MAX];
	char str[STR_SIZE];
	int ret;

	if (0 != (ret = regcomp(&re, pat, 0))) {
		return;
	}

	if (0 != (ret = regexec(&re, comment, REGEX_MATCHES_MAX, pmatch, 0))) {
		regerror(ret, &re, str, STR_SIZE);
		return;
	}

	strncpy(str, comment + pmatch[1].rm_so, (1 + pmatch[1].rm_eo - pmatch[1].rm_so));
	handler.OnTag(TAG_MILDRED_SONGID, (const char *)str);
	regfree(&re);
}

void ScanCommentForMildredUUIDTags(const char *comment, TagHandler &handler) {
	const char *pat = "Mildred UUID: \\([a-fA-F0-9-]*\\)";
	regex_t re;
	regmatch_t pmatch[REGEX_MATCHES_MAX];
	char str[STR_SIZE];
	int ret;

	if (0 != (ret = regcomp(&re, pat, 0))) {
		return;
	}

	if (0 != (ret = regexec(&re, comment, REGEX_MATCHES_MAX, pmatch, 0))) {
		regerror(ret, &re, str, STR_SIZE);
		return;
	}

	strncpy(str, comment + pmatch[1].rm_so, (1 + pmatch[1].rm_eo - pmatch[1].rm_so));
	handler.OnTag(TAG_MILDRED_UUID, (const char *)str);
	regfree(&re);
}

void ScanCommentForMildredTags(const char *value, TagHandler &handler) {
	ScanCommentForMildredSongidTags(value, handler);
	ScanCommentForMildredUUIDTags(value, handler);
}

static void FfmpegScanPairs(AVDictionary *dict, TagHandler &handler) noexcept {
	AVDictionaryEntry *i = nullptr;

	while ((i = av_dict_get(dict, "", i, AV_DICT_IGNORE_SUFFIX)) != nullptr) {
		handler.OnPair(i->key, i->value);
		if (strcmp("comment", i->key) == 0) {
			ScanCommentForMildredTags(i->value, handler);
		}
	}
}

void FfmpegScanDictionary(AVDictionary *dict, TagHandler &handler) noexcept {
	if (handler.WantTag()) {
		for (unsigned i = 0; i < TAG_NUM_OF_ITEM_TYPES; ++i)
			FfmpegScanTag(TagType(i), dict, tag_item_names[i], handler);

		for (const struct tag_table *i = ffmpeg_tags; i->name != nullptr; ++i)
			FfmpegScanTag(i->type, dict, i->name, handler);

		for (const struct tag_table *i = musicbrainz_txxx_tags;
		     i->name != nullptr; ++i)
			FfmpegScanTag(i->type, dict, i->name, handler);
	}

	if (handler.WantPair())
		FfmpegScanPairs(dict, handler);
}
