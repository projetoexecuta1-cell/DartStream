#pragma once

#include <QMainWindow>

class QLabel;
class QFrame;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QWidget *createPreviewPanel();
    QWidget *createControlPanel();
    void applyCompactTheme();

    QLabel *m_statusLabel = nullptr;
    QLabel *m_previewLabel = nullptr;
};
