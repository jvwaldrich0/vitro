// SPDX-License-Identifier: GPL-3.0-or-later
#include "shrink.h"

#include <QFile>
#include <csetjmp>
#include <png.h>
#include <vector>
#include <webp/decode.h>

namespace
{
/// Averages row by row. What needs a destructor lives here, where the jumps of libpng cannot skip it.
struct Png {
    QFile file;
    QImage image;
    std::vector<png_byte> row;
    std::vector<int> column; // in the small picture, of each one in the file
    std::vector<quint64> sums; // of a small row: color times opacity, opacity
    std::vector<quint32> counts;
    png_structp png = nullptr;
    png_infop info = nullptr;

    ~Png()
    {
        png_destroy_read_struct(&png, &info, nullptr);
    }

    bool read(QSize size)
    {
        png = png_create_read_struct(
            PNG_LIBPNG_VER_STRING,
            nullptr,
            [](png_structp png, png_const_charp) {
                png_longjmp(png, 1);
            },
            [](png_structp, png_const_charp) { });
        info = png ? png_create_info_struct(png) : nullptr;
        if (!info || setjmp(png_jmpbuf(png))) {
            return false;
        }
        png_set_read_fn(png, &file, [](png_structp png, png_bytep data, size_t length) {
            if (static_cast<QFile *>(png_get_io_ptr(png))->read(reinterpret_cast<char *>(data), length) != qint64(length)) {
                png_error(png, "short file");
            }
        });
        png_read_info(png, info);
        if (png_get_interlace_type(png, info) != PNG_INTERLACE_NONE) {
            return false;
        }
        png_set_expand(png);
        png_set_scale_16(png);
        png_set_gray_to_rgb(png);
        png_set_add_alpha(png, 0xff, PNG_FILLER_AFTER);
        png_read_update_info(png, info);
        prepare(size);
        const qint64 height = png_get_image_height(png, info);
        for (qint64 y = 0; y < height; ++y) {
            png_read_row(png, row.data(), nullptr);
            add();
            const int line = y * size.height() / height;
            if ((y + 1) * size.height() / height != line) {
                finish(line);
            }
        }
        return true;
    }

    void prepare(QSize size)
    {
        const qint64 width = png_get_image_width(png, info);
        row.resize(png_get_rowbytes(png, info));
        column.resize(width);
        for (qint64 x = 0; x < width; ++x) {
            column[x] = x * size.width() / width;
        }
        sums.assign(size.width() * 4, 0);
        counts.assign(size.width(), 0);
        image = QImage(size, QImage::Format_RGBA8888_Premultiplied);
    }

    void add()
    {
        const png_byte *pixel = row.data();
        for (const int x : column) {
            quint64 *sum = &sums[x * 4];
            const quint32 alpha = pixel[3];
            sum[0] += pixel[0] * alpha;
            sum[1] += pixel[1] * alpha;
            sum[2] += pixel[2] * alpha;
            sum[3] += alpha;
            ++counts[x];
            pixel += 4;
        }
    }

    void finish(int line)
    {
        uchar *out = image.scanLine(line);
        for (size_t x = 0; x < counts.size(); ++x, out += 4) {
            for (int part = 0; part < 4; ++part) {
                out[part] = sums[x * 4 + part] / (counts[x] * (part < 3 ? 255 : 1));
            }
        }
        std::fill(sums.begin(), sums.end(), 0);
        std::fill(counts.begin(), counts.end(), 0);
    }
};

QImage webp(const QString &path, QSize size)
{
    // not mapped: a file cut short meanwhile would take the whole program down
    constexpr qint64 most = 64 << 20;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > most) {
        return {};
    }
    const QByteArray bytes = file.read(file.size());
    if (bytes.isEmpty() || bytes.size() != file.size()) {
        return {};
    }
    const auto data = reinterpret_cast<const uint8_t *>(bytes.constData());
    WebPDecoderConfig config;
    if (!WebPInitDecoderConfig(&config) || WebPGetFeatures(data, bytes.size(), &config.input) != VP8_STATUS_OK || config.input.has_animation) {
        return {};
    }
    QImage image(size, QImage::Format_RGBA8888_Premultiplied);
    config.options.use_scaling = 1;
    config.options.scaled_width = size.width();
    config.options.scaled_height = size.height();
    config.output.colorspace = MODE_rgbA;
    config.output.is_external_memory = 1;
    config.output.u.RGBA = {image.bits(), int(image.bytesPerLine()), size_t(image.sizeInBytes())};
    return WebPDecode(data, bytes.size(), &config) == VP8_STATUS_OK ? image : QImage();
}
}

QImage shrunk(const QString &path, const QByteArray &format, QSize size)
{
    if (format == "webp") {
        return webp(path, size);
    }
    if (format == "png") {
        Png png;
        png.file.setFileName(path);
        if (png.file.open(QIODevice::ReadOnly) && png.read(size)) {
            return png.image;
        }
    }
    return {};
}
