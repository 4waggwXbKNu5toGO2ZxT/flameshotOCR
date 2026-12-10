// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 flameshot contributors

#include "ocrengine.h"

#include <QBuffer>
#include <QGuiApplication>
#include <QImage>
#include <QThreadPool>

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>

#pragma comment(lib, "windowsapp.lib")

namespace {

// The Windows SDK also defines OcrEngine inside the winrt namespaces, so
// the winrt types below are always spelled out to keep them unambiguous.
QVector<Ocr::TextLine> recognizeImage(const QByteArray& pngData, QString& error)
{
    using namespace winrt::Windows::Globalization;
    using namespace winrt::Windows::Graphics::Imaging;
    using namespace winrt::Windows::Media::Ocr;
    using namespace winrt::Windows::Storage::Streams;

    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (winrt::hresult_error const&) {
        // Already initialized with a different apartment type, that's fine.
    }

    InMemoryRandomAccessStream stream;
    DataWriter writer(stream);
    const uint8_t* first =
      reinterpret_cast<const uint8_t*>(pngData.constData());
    writer.WriteBytes(
      winrt::array_view<uint8_t const>(first, first + pngData.size()));
    writer.StoreAsync().get();
    writer.FlushAsync().get();
    writer.DetachStream();
    stream.Seek(0);

    auto decoder = BitmapDecoder::CreateAsync(stream).get();
    auto bitmap = decoder
                    .GetSoftwareBitmapAsync(BitmapPixelFormat::Bgra8,
                                            BitmapAlphaMode::Premultiplied)
                    .get();

    winrt::Windows::Media::Ocr::OcrEngine engine =
      OcrEngine::TryCreateFromUserProfileLanguages();
    if (!engine) {
        // Fall back to the first installed OCR language.
        auto languages = OcrEngine::AvailableRecognizerLanguages();
        if (languages.Size() > 0) {
            engine = OcrEngine::TryCreateFromLanguage(languages.GetAt(0));
        }
    }
    if (!engine) {
        error = QObject::tr("No OCR language pack installed. Install one "
                            "under Settings > Time & Language > Language & "
                            "region.");
        return {};
    }

    auto result = engine.RecognizeAsync(bitmap).get();

    QVector<Ocr::TextLine> lines;
    lines.reserve(int(result.Lines().Size()));
    for (auto&& line : result.Lines()) {
        Ocr::TextLine words;
        words.reserve(int(line.Words().Size()));
        for (auto&& word : line.Words()) {
            const auto rect = word.BoundingRect();
            words.append(
              { QRectF(rect.X, rect.Y, rect.Width, rect.Height),
                QString::fromStdString(winrt::to_string(word.Text())) });
        }
        lines.append(words);
    }
    return lines;
}
} // namespace

namespace Ocr {

void recognize(const QImage& image, const RecognizeCallback& callback)
{
    // QImage is safe to use off the GUI thread, QPixmap is not, so callers
    // hand us a plain image in device pixels.
    QThreadPool::globalInstance()->start([image, callback]() {
        QString error;
        QVector<TextLine> lines;
        try {
            QByteArray pngData;
            QBuffer buffer(&pngData);
            buffer.open(QIODevice::WriteOnly);
            image.save(&buffer, "PNG");
            buffer.close();

            lines = recognizeImage(pngData, error);
        } catch (const winrt::hresult_error& e) {
            lines.clear();
            error = QString::fromStdWString(e.message().c_str());
        } catch (const std::exception& e) {
            lines.clear();
            error = QString::fromUtf8(e.what());
        }

        QMetaObject::invokeMethod(
          QGuiApplication::instance(),
          [callback, lines, error]() { callback(lines, error); },
          Qt::QueuedConnection);
    });
}

QString assembleText(const QVector<Word>& words,
                     const QVector<int>& wordLines,
                     int first,
                     int last)
{
    QString text;
    text.reserve(words.size() * 8);
    for (int i = first; i <= last && i < words.size(); ++i) {
        if (i > first && wordLines.at(i) != wordLines.at(i - 1)) {
            text += QLatin1Char('\n');
        } else if (i > first) {
            text += QLatin1Char(' ');
        }
        text += words.at(i).text;
    }
    return text;
}

} // namespace Ocr
