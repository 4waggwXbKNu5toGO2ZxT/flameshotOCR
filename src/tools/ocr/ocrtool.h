// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 flameshot contributors

#pragma once

#include "tools/abstractactiontool.h"

// Toggleable "extract text" mode: while this tool is the active button,
// the text detected by Ocr in the capture becomes selectable and Ctrl+C
// copies the selected text instead of the screenshot. The actual
// interaction lives in CaptureWidget.
class OcrTool : public AbstractActionTool
{
    Q_OBJECT
public:
    explicit OcrTool(QObject* parent = nullptr);

    bool isSelectable() const override;
    bool closeOnButtonPressed() const override;

    QIcon icon(const QColor& background, bool inEditor) const override;
    QString name() const override;
    QString description() const override;

    CaptureTool* copy(QObject* parent = nullptr) override;

protected:
    CaptureTool::Type type() const override;

public slots:
    void pressed(CaptureContext& context) override;
};
