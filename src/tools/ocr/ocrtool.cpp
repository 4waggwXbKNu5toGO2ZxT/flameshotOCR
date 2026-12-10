// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 flameshot contributors

#include "ocrtool.h"

#include <QPainter>

OcrTool::OcrTool(QObject* parent)
  : AbstractActionTool(parent)
{}

bool OcrTool::isSelectable() const
{
    // Stays active while the user selects text in the capture.
    return true;
}

bool OcrTool::closeOnButtonPressed() const
{
    return false;
}

QIcon OcrTool::icon(const QColor& background, bool inEditor) const
{
    Q_UNUSED(inEditor)
    return QIcon(iconPath(background) + "text-extract.svg");
}

QString OcrTool::name() const
{
    return tr("Extract text");
}

CaptureTool::Type OcrTool::type() const
{
    return CaptureTool::TYPE_OCR;
}

QString OcrTool::description() const
{
    return tr("Select text in the screenshot, Ctrl+C copies it");
}

CaptureTool* OcrTool::copy(QObject* parent)
{
    return new OcrTool(parent);
}

void OcrTool::pressed(CaptureContext& context)
{
    Q_UNUSED(context)
    // Activation only flips CaptureWidget into text selection mode; the
    // recognized text was already extracted in the background.
}
