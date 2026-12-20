# DartStream

Aplicativo desktop de transmissão e gravação para Windows, planejado para computadores modestos.

> **Estado atual:** fundação Win32 compilada com sucesso pelo GitHub Actions. Esta build é somente uma janela inicial; ainda não captura, grava nem transmite. Não é uma versão pronta para uso.

## Objetivo de hardware

- Windows 10/11, 64 bits.
- Requisito mínimo de projeto: 8 GB de RAM.
- CPUs antigas e GPUs variadas, com detecção de recursos disponível.
- Prioridade: baixo consumo medido de CPU, RAM e GPU.

## Direção de produto

- Interface compacta em português brasileiro.
- Perfis iniciais de vídeo: horizontal 1280×720 e vertical 720×1280, ambos a 30 FPS.
- Uma plataforma de transmissão por vez.
- Gravação local MKV.
- Captura de tela/janela, webcams, imagens, vídeos, textos e áudio.
- Fontes ativadas sob demanda; pré-visualização desligável.
- Sem telemetria e sem inicialização automática com o Windows.

## Arquitetura em evolução

A janela inicial usa a API Win32 nativa para reduzir dependências da interface. O motor de mídia ainda será integrado. A decisão entre libobs e integração direta com componentes de mídia será validada por viabilidade de compilação, licenciamento, tamanho do pacote e desempenho em PCs de 8 GB.

## Compilação

O workflow do GitHub Actions compila a fundação para Windows x64 em configuração Release. Os artefatos atuais não representam uma versão funcional de transmissão.

Consulte:
- [Arquitetura](docs/ARCHITECTURE.md)
- [Diretrizes de desempenho](docs/PERFORMANCE.md)
- [Estado de compilação](https://github.com/projetoexecuta1-cell/DartStream/actions)

## Segurança

- Nunca registrar chaves RTMP em logs.
- Se o armazenamento de chaves for implementado, deverá ser opcional e protegido pelo Windows.
- Não iniciar transmissão automaticamente após falha ou reinicialização.
- Preservar cenas, perfis e configurações durante atualizações.
- Não apagar gravações do usuário.

## Licenciamento

As licenças de todas as dependências e componentes incorporados deverão ser identificadas e cumpridas antes da distribuição. O uso de libobs exige observar os termos GPL aplicáveis e disponibilizar os avisos e fontes correspondentes.
