#include "MainWindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("DartStream");
    resize(1040, 650);
    setMinimumSize(780, 500);

    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);

    root->addWidget(createPreviewPanel(), 3);
    root->addWidget(createControlPanel(), 2);
    setCentralWidget(central);

    m_statusLabel = new QLabel("Pronto — transmissão e gravação desligadas", this);
    statusBar()->addWidget(m_statusLabel, 1);

    applyCompactTheme();
}

QWidget *MainWindow::createPreviewPanel()
{
    auto *panel = new QFrame(this);
    panel->setObjectName("panel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(10, 10, 10, 10);

    auto *title = new QLabel("PRÉ-VISUALIZAÇÃO", panel);
    title->setObjectName("sectionTitle");

    m_previewLabel = new QLabel(
        "Pré-visualização inativa\n\nAtive uma fonte quando estiver pronto.",
        panel);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setObjectName("preview");
    m_previewLabel->setMinimumHeight(280);

    auto *hint = new QLabel(
        "Dica de desempenho: mantenha apenas as fontes necessárias ativas.",
        panel);
    hint->setWordWrap(true);
    hint->setObjectName("muted");

    layout->addWidget(title);
    layout->addWidget(m_previewLabel, 1);
    layout->addWidget(hint);
    return panel;
}

QWidget *MainWindow::createControlPanel()
{
    auto *panel = new QFrame(this);
    panel->setObjectName("panel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(12, 10, 12, 12);
    layout->setSpacing(8);

    auto *title = new QLabel("CONTROLES", panel);
    title->setObjectName("sectionTitle");

    auto *profile = new QLabel("Perfil: 720p · 30 FPS · Horizontal", panel);
    profile->setObjectName("muted");

    auto *scenesTitle = new QLabel("CENAS", panel);
    scenesTitle->setObjectName("sectionTitle");
    auto *sceneA = new QPushButton("Cena principal");
    auto *sceneB = new QPushButton("Cena vertical");
    sceneA->setEnabled(false);
    sceneB->setEnabled(false);

    auto *sourcesTitle = new QLabel("FONTES", panel);
    sourcesTitle->setObjectName("sectionTitle");
    auto *sources = new QLabel(
        "Captura de tela\nWebcam\nImagem / vídeo\nTexto / logotipo\nMicrofone / áudio do sistema",
        panel);
    sources->setObjectName("muted");

    auto *record = new QPushButton("Iniciar gravação");
    auto *stream = new QPushButton("Iniciar transmissão");
    record->setEnabled(false);
    stream->setEnabled(false);

    auto *notice = new QLabel(
        "Fundação da interface. Os controles serão habilitados após a integração "
        "e os testes do motor de mídia.",
        panel);
    notice->setWordWrap(true);
    notice->setObjectName("muted");

    layout->addWidget(title);
    layout->addWidget(profile);
    layout->addSpacing(6);
    layout->addWidget(scenesTitle);
    layout->addWidget(sceneA);
    layout->addWidget(sceneB);
    layout->addSpacing(6);
    layout->addWidget(sourcesTitle);
    layout->addWidget(sources);
    layout->addStretch(1);
    layout->addWidget(record);
    layout->addWidget(stream);
    layout->addWidget(notice);

    return panel;
}

void MainWindow::applyCompactTheme()
{
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background: #15191f;
            color: #e7edf4;
        }
        QFrame#panel {
            background: #202630;
            border: 1px solid #303a46;
            border-radius: 7px;
        }
        QLabel#sectionTitle {
            color: #a9c9e8;
            font-weight: 700;
            letter-spacing: 1px;
        }
        QLabel#preview {
            background: #0d1117;
            border: 1px solid #303a46;
            border-radius: 5px;
            color: #9aa8b6;
        }
        QLabel#muted {
            color: #9aa8b6;
        }
        QPushButton {
            background: #2b3541;
            border: 1px solid #3a4654;
            border-radius: 5px;
            padding: 8px;
            text-align: left;
        }
        QPushButton:disabled {
            color: #718091;
            background: #252c35;
        }
    )");
}
