// Finds the frames that flash in a recording of every presented frame (SART_WATCH, SlDisplayWatch.h).
//
// watch_flicker <recording> <from seconds> <pictures.bmp>
//
// The frames are compared in cells of 8x8 pixels. A cell flashes when, for one to three frames, it is brighter or
// darker than both the frame before and the one after, by more than those two differ from each other: things that
// move, fade or cut to another camera do not. A flash's strength is the number of its cells times the strongest one's
// difference (of 255). The strongest flashes' frames (before, at, after) are written one row each.
// Exit code: 0 none, 2 some, 1 error.
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace
{
	const int kCell = 8;
	const int kLongest = 3;             // frames a flash lasts at most
	const float kCellDifference = 4.0f; // a cell differing by less is not counted
	const float kStrength = 500.0f;     // a flash weaker than this is not seen (a few cells: a spark, a blinking light)
	const size_t kPictures = 12;        // rows

	// SlDisplayWatchFrame
	struct Frame
	{
		unsigned int magic;
		unsigned int width;
		unsigned int height;
		unsigned int number;
		double presentMs;
		unsigned int tick;
		float alpha;
		unsigned int renderOnly;
		float exposure;
	};

	struct Flash
	{
		size_t at;
		int length;
		int cells;
		float peak;
		int x;
		int y;

		float Strength() const
		{
			return static_cast<float>(cells) * peak;
		}
	};

	bool Stronger(const Flash& a, const Flash& b)
	{
		return a.Strength() > b.Strength();
	}

	bool WritePictures(const char* name, FILE* in, size_t recordBytes, int width, int height, const std::vector<Flash>& flashes, size_t frames)
	{
		const size_t rows = flashes.size() < kPictures ? flashes.size() : kPictures;
		const int outWidth = width * 3;
		const int outHeight = height * static_cast<int>(rows);
		const size_t stride = (static_cast<size_t>(outWidth) * 3 + 3) & ~static_cast<size_t>(3);
		std::vector<unsigned char> pixels(stride * outHeight);
		std::vector<unsigned char> record(recordBytes);
		for (size_t row = 0; row < rows; ++row)
		{
			const Flash& flash = flashes[row];
			const size_t shown[3] = { flash.at - 1, flash.at, flash.at + flash.length };
			for (int column = 0; column < 3; ++column)
			{
				if (shown[column] >= frames || _fseeki64(in, static_cast<long long>(shown[column] * recordBytes), SEEK_SET) != 0
					|| fread(&record[0], recordBytes, 1, in) != 1)
				{
					return false;
				}
				for (int y = 0; y < height; ++y)
				{
					const size_t line = outHeight - 1 - (row * height + y);
					memcpy(&pixels[line * stride + static_cast<size_t>(column) * width * 3], &record[sizeof(Frame) + static_cast<size_t>(y) * width * 3],
						static_cast<size_t>(width) * 3);
				}
			}
		}
		unsigned char header[54] = { 'B', 'M' };
		const unsigned int words[][2] = { { 2, static_cast<unsigned int>(54 + pixels.size()) }, { 10, 54 }, { 14, 40 },
			{ 18, static_cast<unsigned int>(outWidth) }, { 22, static_cast<unsigned int>(outHeight) }, { 26, 1 | 24 << 16 } };
		for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); ++i)
		{
			memcpy(header + words[i][0], &words[i][1], 4);
		}
		FILE* const out = fopen(name, "wb");
		if (out == 0)
		{
			return false;
		}
		const bool written = fwrite(header, sizeof(header), 1, out) == 1 && fwrite(&pixels[0], pixels.size(), 1, out) == 1;
		return fclose(out) == 0 && written;
	}
}

int main(int argc, char** argv)
{
	FILE* const in = argc == 4 ? fopen(argv[1], "rb") : 0;
	Frame first;
	if (in == 0 || fread(&first, sizeof(first), 1, in) != 1 || first.magic != 0x4D524657u || first.width < 8 || first.height < 8)
	{
		fprintf(stderr, "watch_flicker <recording> <from seconds> <pictures.bmp>: no recording\n");
		return 1;
	}
	const int width = static_cast<int>(first.width);
	const int height = static_cast<int>(first.height);
	const int across = width / kCell;
	const size_t cells = static_cast<size_t>(across) * (height / kCell);
	const size_t recordBytes = sizeof(Frame) + static_cast<size_t>(width) * height * 3;
	const double from = atof(argv[2]) * 1000.0;

	// each frame's cells, from the first frame asked for
	std::vector<Frame> frames;
	std::vector<float> means;
	std::vector<unsigned char> record(recordBytes);
	size_t skipped = 0;
	rewind(in);
	while (fread(&record[0], recordBytes, 1, in) == 1)
	{
		Frame frame;
		memcpy(&frame, &record[0], sizeof(frame));
		if (frame.magic != first.magic || frame.width != first.width || frame.height != first.height)
		{
			fprintf(stderr, "the size of the screen changed at frame %u\n", frame.number);
			return 1;
		}
		if (frame.presentMs < from)
		{
			++skipped;
			continue;
		}
		const size_t base = means.size();
		means.resize(base + cells);
		for (size_t cell = 0; cell < cells; ++cell)
		{
			const unsigned char* line = &record[sizeof(Frame) + ((cell / across) * width + cell % across) * kCell * 3];
			unsigned int sum = 0;
			for (int y = 0; y < kCell; ++y, line += width * 3)
			{
				for (int x = 0; x < kCell * 3; ++x)
				{
					sum += line[x];
				}
			}
			means[base + cell] = static_cast<float>(sum) / (kCell * kCell * 3);
		}
		frames.push_back(frame);
	}
	if (frames.size() < 3)
	{
		fprintf(stderr, "no frames after %s s\n", argv[2]);
		return 1;
	}

	unsigned int missed = 0;
	double longest = 0.0;
	for (size_t i = 1; i < frames.size(); ++i)
	{
		missed += frames[i].number - frames[i - 1].number - 1;
		longest = (std::max)(longest, frames[i].presentMs - frames[i - 1].presentMs);
	}
	const double seconds = (frames.back().presentMs - frames.front().presentMs) / 1000.0;
	printf("%u frames in %.1f s, %u not recorded, the longest %.0f ms\n", static_cast<unsigned int>(frames.size()), seconds, missed, longest);

	std::vector<Flash> flashes;
	for (size_t i = 1; i + 1 < frames.size(); ++i)
	{
		Flash best = { 0, 0, 0, 0.0f, 0, 0 };
		for (int length = 1; length <= kLongest && i + length < frames.size(); ++length)
		{
			const float* const before = &means[(i - 1) * cells];
			const float* const after = &means[(i + length) * cells];
			Flash flash = { i, length, 0, 0.0f, 0, 0 };
			for (size_t cell = 0; cell < cells; ++cell)
			{
				float low = before[cells + cell];
				float high = low;
				for (int k = 1; k < length; ++k)
				{
					const float value = before[(k + 1) * cells + cell];
					low = (std::min)(low, value);
					high = (std::max)(high, value);
				}
				const float brighter = low - (std::max)(before[cell], after[cell]);
				const float darker = (std::min)(before[cell], after[cell]) - high;
				const float difference = (std::max)(brighter, darker) - fabsf(before[cell] - after[cell]);
				flash.cells += difference > kCellDifference ? 1 : 0;
				if (difference > flash.peak)
				{
					flash.peak = difference;
					flash.x = static_cast<int>(cell) % across * kCell;
					flash.y = static_cast<int>(cell) / across * kCell;
				}
			}
			if (flash.Strength() > best.Strength())
			{
				best = flash;
			}
		}
		if (best.Strength() < kStrength)
		{
			continue;
		}
		if (!flashes.empty() && i < flashes.back().at + flashes.back().length + 1)
		{
			if (Stronger(best, flashes.back()))
			{
				flashes.back() = best;
			}
			continue;
		}
		flashes.push_back(best);
	}

	printf("%u flashes", static_cast<unsigned int>(flashes.size()));
	if (!flashes.empty())
	{
		printf(", one in %.0f s", seconds / flashes.size());
	}
	printf("\n");
	std::sort(flashes.begin(), flashes.end(), Stronger);
	for (size_t i = 0; i < flashes.size(); ++i)
	{
		Flash& flash = flashes[i];
		const Frame& frame = frames[flash.at];
		printf("  %8.2f s  frame %6u  %d long  %4d cells  %3.0f at %d,%d  tick %u + %.2f%s  exposure %.3f\n", frame.presentMs / 1000.0, frame.number,
			flash.length, flash.cells, flash.peak, flash.x, flash.y, frame.tick, frame.alpha, frame.renderOnly != 0 ? " (render only)" : "", frame.exposure);
		flash.at += skipped;
	}
	if (flashes.empty())
	{
		return 0;
	}
	if (!WritePictures(argv[3], in, recordBytes, width, height, flashes, frames.size() + skipped))
	{
		fprintf(stderr, "the pictures could not be written\n");
		return 1;
	}
	return 2;
}
