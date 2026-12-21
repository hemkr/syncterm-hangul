/*
 * Hangul 16x16 composition using the iolo 8x4x4 fonts (tbg1..tbg5.fnt).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __unix__
#include <unistd.h>
#endif
#ifdef _WIN32
#include <direct.h>
#endif

#include "hangul.h"

#define HANGUL_FONT_SIZE (360 * 32)

static uint8_t *hangul_fonts[HANGUL_STYLE_COUNT];
static bool hangul_attempted[HANGUL_STYLE_COUNT];

static const uint8_t cho_kind_without_jong[21] = {
	0,0,0,0,0,0,0,0,1,3,3,3,1,2,4,4,4,2,1,3,0
};
static const uint8_t cho_kind_with_jong[21] = {
	5,5,5,5,5,5,5,5,6,7,7,7,6,6,7,7,7,6,6,7,5
};
static const uint8_t jong_kind_by_jung[21] = {
	0,2,0,2,1,2,1,2,3,0,2,1,3,3,1,2,1,3,3,1,1
};

static char *
hangul_dirname(const char *path, char *out, size_t outsz)
{
	const char *slash;
	size_t len;

	if (path == NULL || out == NULL || outsz == 0)
		return NULL;
	slash = strrchr(path, '/');
#ifdef _WIN32
	const char *bslash = strrchr(path, '\\');
	if (bslash != NULL && (slash == NULL || bslash > slash))
		slash = bslash;
#endif
	if (slash == NULL) {
		snprintf(out, outsz, ".");
		return out;
	}
	len = (size_t)(slash - path);
	if (len >= outsz)
		len = outsz - 1;
	memcpy(out, path, len);
	out[len] = '\0';
	return out;
}

static uint8_t *
hangul_read_file(const char *path)
{
	FILE *fp;
	long sz;
	uint8_t *data = NULL;

	if (path == NULL || path[0] == '\0')
		return NULL;
	fp = fopen(path, "rb");
	if (fp == NULL)
		return NULL;
	if (fseek(fp, 0, SEEK_END) == 0)
		sz = ftell(fp);
	else
		sz = -1;
	if (sz == HANGUL_FONT_SIZE && fseek(fp, 0, SEEK_SET) == 0) {
		data = malloc(HANGUL_FONT_SIZE);
		if (data != NULL && fread(data, 1, HANGUL_FONT_SIZE, fp) != HANGUL_FONT_SIZE) {
			free(data);
			data = NULL;
		}
	}
	fclose(fp);
	return data;
}

static uint8_t *
hangul_try_path(const char *dir, const char *filename)
{
	char path[4096];

	if (dir == NULL || dir[0] == '\0')
		return NULL;
	snprintf(path, sizeof(path), "%s/%s", dir, filename);
	return hangul_read_file(path);
}

static uint8_t *
hangul_search_parents(const char *start, const char *filename)
{
	char dir[4096];
	int depth;

	if (start == NULL || start[0] == '\0')
		return NULL;
	snprintf(dir, sizeof(dir), "%s", start);
	for (depth = 0; depth < 8 && dir[0] != '\0'; depth++) {
		char candidate[8192];
		uint8_t *data;
		char *slash;

		snprintf(candidate, sizeof(candidate), "%s/hangulfont", dir);
		data = hangul_try_path(candidate, filename);
		if (data != NULL)
			return data;
		slash = strrchr(dir, '/');
#ifdef _WIN32
		{
			char *bslash = strrchr(dir, '\\');
			if (bslash != NULL && (slash == NULL || bslash > slash))
				slash = bslash;
		}
#endif
		if (slash == NULL || slash == dir)
			break;
		*slash = '\0';
	}
	return NULL;
}

static uint8_t *
hangul_load_style(int style)
{
	char filename[32];
	char exedir[4096];
	char cwd[4096];
	char dir[4096];
	const char *envdir;
	uint8_t *data;
	int i;

	static const char * const subdirs[] = {
		"hangulfont",
		"../hangulfont",
		"../../hangulfont",
		"../share/syncterm/hangulfont",
		"../../share/syncterm/hangulfont",
		"/usr/share/syncterm/hangulfont",
		"/usr/local/share/syncterm/hangulfont",
		"/usr/share/syncterm",
		"/usr/local/share/syncterm",
		NULL
	};

	snprintf(filename, sizeof(filename), "tbg%d.fnt", style + 1);

	envdir = getenv("SYNCTERM_HANGUL_DIR");
	if (envdir != NULL) {
		data = hangul_try_path(envdir, filename);
		if (data != NULL)
			return data;
	}

	for (i = 0; subdirs[i] != NULL; i++) {
		data = hangul_try_path(subdirs[i], filename);
		if (data != NULL)
			return data;
	}

#ifndef _WIN32
	if (getcwd(cwd, sizeof(cwd)) != NULL) {
		data = hangul_search_parents(cwd, filename);
		if (data != NULL)
			return data;
	}
#else
	if (_getcwd(cwd, sizeof(cwd)) != NULL) {
		data = hangul_search_parents(cwd, filename);
		if (data != NULL)
			return data;
	}
#endif

#ifdef __unix__
	{
		ssize_t len = readlink("/proc/self/exe", exedir, sizeof(exedir) - 1);
		if (len > 0) {
			exedir[len] = '\0';
			if (hangul_dirname(exedir, dir, sizeof(dir)) != NULL) {
				data = hangul_try_path(dir, filename);
				if (data != NULL)
					return data;
				data = hangul_search_parents(dir, filename);
				if (data != NULL)
					return data;
			}
		}
	}
#endif
#ifndef _WIN32
	(void)hangul_dirname;
#endif
	return NULL;
}

static void
hangul_ensure_loaded(void)
{
	int i;

	for (i = 0; i < HANGUL_STYLE_COUNT; i++) {
		if (hangul_attempted[i])
			continue;
		hangul_attempted[i] = true;
		hangul_fonts[i] = hangul_load_style(i);
	}
}

bool
hangul_style_available(int style)
{
	if (style < 0 || style >= HANGUL_STYLE_COUNT)
		return false;
	hangul_ensure_loaded();
	return hangul_fonts[style] != NULL;
}

bool
hangul_compose(int style, uint16_t syllable, uint16_t rows[16])
{
	const uint8_t *font;
	unsigned int cho, jung, jong;
	unsigned int cho_kind, jung_kind, jong_kind;
	unsigned int cho_glyph, jung_glyph, jong_glyph;
	unsigned int y;
	uint16_t out[16];
	const uint8_t *g;

	if (style < 0 || style >= HANGUL_STYLE_COUNT || syllable >= 11172 || rows == NULL)
		return false;
	hangul_ensure_loaded();
	font = hangul_fonts[style];
	if (font == NULL)
		return false;

	cho = syllable / 588;
	jung = (syllable % 588) / 28;
	jong = syllable % 28;
	if (jong == 0) {
		cho_kind = cho_kind_without_jong[jung];
		jung_kind = (cho == 0 || cho == 15) ? 0 : 1;
		jong_kind = 0;
	}
	else {
		cho_kind = cho_kind_with_jong[jung];
		jung_kind = (cho == 0 || cho == 15) ? 2 : 3;
		jong_kind = jong_kind_by_jung[jung];
	}
	cho_glyph = 20 * cho_kind + cho + 1;
	jung_glyph = 160 + 22 * jung_kind + jung + 1;
	jong_glyph = 248 + 28 * jong_kind + jong;

	memset(out, 0, sizeof(out));
	g = font + cho_glyph * 32;
	for (y = 0; y < 16; y++)
		out[y] |= (uint16_t)((g[y * 2] << 8) | g[y * 2 + 1]);
	g = font + jung_glyph * 32;
	for (y = 0; y < 16; y++)
		out[y] |= (uint16_t)((g[y * 2] << 8) | g[y * 2 + 1]);
	if (jong != 0) {
		g = font + jong_glyph * 32;
		for (y = 0; y < 16; y++)
			out[y] |= (uint16_t)((g[y * 2] << 8) | g[y * 2 + 1]);
	}
	memcpy(rows, out, sizeof(out));
	return true;
}
