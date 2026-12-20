# DartStream

Aplicativo desktop de transmissão e gravação para Windows, com interface compacta e foco em eficiência em computadores modestos.

> **Status:** projeto em fase inicial. Ainda não há versão executável. Recursos e desempenho só serão considerados concluídos após implementação, compilação e testes em hardware real.

## Objetivos

- Windows 10 e 11, 64 bits.
- Interface em português brasileiro, tema escuro e layout compacto.
- Motor de mídia baseado em **OBS Studio / libobs**.
- Transmissão RTMP para uma plataforma por vez.
- Gravação local em MKV.
- Cenas horizontais (1280×720) e verticais (720×1280), inicialmente a 30 FPS.
- Captura de tela/janela, webcams, imagens, vídeos, textos e fontes de áudio.
- Operação offline para preparar cenas e gravar.
- Sem telemetria e sem inicialização automática com o Windows.
- Atualizações distribuídas por GitHub Releases, com confirmação do usuário.

## Arquitetura planejada

- C++ e Qt 6 para a interface.
- libobs para composição, captura, codificação, transmissão e gravação.
- CMake para configuração e compilação.
- GitHub Actions para automatizar builds Windows.
- GitHub Releases para distribuir instaladores e versões portáteis.

## Princípios de segurança

- Nunca registrar chaves RTMP em logs.
- Se o usuário optar por salvar uma chave, protegê-la usando recursos do Windows.
- Não iniciar uma transmissão automaticamente após falha ou reinicialização.
- Preservar cenas, perfis e configurações durante atualizações.
- Não apagar gravações do usuário.

## Desenvolvimento

O desenvolvimento será dividido em etapas: fundação, cenas e fontes, áudio, transmissão/gravação, diagnóstico e otimização, empacotamento e testes.

Consulte [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) para a arquitetura inicial.

## Licenciamento

O projeto deverá respeitar a GPL-2.0-or-later aplicável ao libobs e as licenças de todas as dependências. Os avisos e textos de licença serão incluídos antes da distribuição de builds.
