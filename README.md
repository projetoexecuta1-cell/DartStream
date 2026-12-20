# DartStream

Aplicativo desktop de gravação e transmissão para Windows, projetado para funcionar em computadores modestos.

> **Estado atual:** fundação Win32 compilada pelo GitHub Actions, com captura estática experimental. Ainda não é uma versão funcional de gravação ou transmissão.

## Objetivo

- Windows 10/11, 64 bits.
- Alvo inicial: PCs com 8 GB de RAM e CPUs antigas, sujeito a testes reais.
- Interface compacta em português brasileiro.
- Prioridade em baixo consumo de CPU, RAM e GPU.
- Horizontal 1280×720 e vertical 720×1280, inicialmente a 30 FPS.
- Uma plataforma por vez.
- Gravação local MKV.
- Sem telemetria e sem inicialização automática com o Windows.

## Direção técnica

O OBS é apenas uma referência de recursos, não uma base obrigatória. O DartStream seguirá uma arquitetura própria e mínima, priorizando APIs nativas do Windows:

- Win32 para interface.
- Windows Graphics Capture ou Desktop Duplication para captura, conforme compatibilidade.
- WASAPI para áudio.
- Media Foundation para codificação quando os codecs/encoders disponíveis atenderem aos requisitos.
- Um componente de mux/transporte RTMP enxuto, selecionado e auditado separadamente.
- Fallback de software apenas quando o hardware não oferecer codificação adequada e o computador suportar a carga.

Não incorporar libobs nem dependências extensas sem uma justificativa mensurável. A compatibilidade será definida por versões do Windows, hardware e testes — não será prometido funcionamento em literalmente qualquer PC.

## Compilação

O workflow atual compila apenas a fundação Win32 x64. O artefato não representa uma versão pronta para uso.

Consulte [Arquitetura](docs/ARCHITECTURE.md), [Desempenho](docs/PERFORMANCE.md) e [Plano do motor leve](docs/ENGINE_SPIKE.md).

## Segurança

- Nunca registrar chaves RTMP em logs.
- Não iniciar transmissão automaticamente após falha ou reinicialização.
- Preservar cenas, perfis e configurações durante atualizações.
- Não apagar gravações do usuário.
- Auditar licenças de qualquer dependência antes de distribuir.
