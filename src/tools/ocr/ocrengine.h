// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 flameshot contributors

#pragma once

#include <QRectF>
#include <QString>
#include <QVector>
#include <functional>

class QImage;

// Text extraction with the OCR engine built into Windows 10/11
// (Windows.Media.Ocr, the same engine used by PowerToys Text Extractor).
// Fully offscreen: it never modifies the screenshot.
namespace Ocr {
struct Word
{
    // Bounding box in device pixels, relative to the image top-left.
    QRectF rect;
    QString text;
};

using TextLine = QVector<Word>;

// lines is empty on failure, in which case error is non-empty.
using RecognizeCallback =
  std::function<void(const QVector<TextLine>& lines, const QString& error)>;

// Asynchronous: runs on a worker thread, callback invoked on the GUI
// thread.
void recognize(const QImage& image, const RecognizeCallback& callback);

// Joins words [first, last] of `words` into plain text, using spaces
// between words of the same line and newlines between lines.
// wordLines maps each word index to its line index.
QString assembleText(const QVector<Word>& words,
                     const QVector<int>& wordLines,
                     int first,
                     int last);
}
