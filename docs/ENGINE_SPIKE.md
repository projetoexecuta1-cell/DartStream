# Motor de mídia — avaliação de integração

**Status:** decisão técnica preliminar; nenhuma integração foi feita ainda.  
**Data:** 2026-12-20

## Decisão

Manter a interface do DartStream em Win32/C++ e usar o **libobs** como candidato principal para o motor de mídia. Não migrar a interface para Qt neste momento.

A escolha é adequada ao escopo porque o DartStream precisa de captura, composição de cenas, fontes, áudio, codificação e saída RTMP. Reimplementar esses subsistemas com APIs avulsas aumentaria muito o prazo e a superfície de bugs.

## O que foi verificado

- O projeto OBS mantém o libobs como biblioteca compartilhada C/C++ e o expõe como alvo CMake `OBS::libobs`.
- O CMake atual do OBS requer CMake 3.28 ou superior (na linha principal consultada).
- O libobs atual declara dependências como FFmpeg 8, SIMDe, Threads, ZLIB, uthash e jansson; no Windows também há dependências específicas como w32-pthreads.
- O frontend completo do OBS é uma camada separada e exige Qt. Isso não significa que o DartStream precise adotar Qt para consumir libobs.
- A documentação oficial do OBS descreve uma cadeia de build Windows com Visual Studio 2022, Windows SDK, CMake, Git e dependências pré-compiladas. Portanto, o build atual do DartStream, que só compila um executável Win32 com CMake 3.21, não é suficiente para integrar libobs diretamente.

## Consequências

1. A integração deve ser feita sem o frontend do OBS e sem Qt, preservando a interface Win32.
2. Será necessário compilar/obter uma distribuição reproduzível de libobs, seus headers, módulos e dependências de runtime.
3. O executável sozinho não será suficiente: a distribuição deverá incluir as DLLs e módulos necessários, com os caminhos de busca configurados corretamente.
4. A seleção e o empacotamento de módulos de captura, renderização e codificação precisam ser testados no Windows real.
5. O licenciamento de cada componente distribuído deverá ser auditado antes de publicar instaladores.

## Plano de prova de conceito

### Etapa 1 — prova de build
- Fixar uma versão/tag específica do OBS, em vez de acompanhar `master`.
- Preparar um build Windows x64 reproduzível do núcleo libobs, desativando frontend e recursos não necessários quando a configuração upstream permitir.
- Produzir artefato de CI contendo biblioteca, headers de desenvolvimento e runtime mínimo.
- Registrar tamanho do pacote, tempo de build e dependências carregadas.

### Etapa 2 — inicialização no DartStream
- Ligar o DartStream a `OBS::libobs` por CMake.
- Inicializar e finalizar libobs corretamente.
- Exibir no painel o resultado da inicialização e registrar erros em log.
- Não habilitar ainda gravação ou transmissão.

### Etapa 3 — vídeo contínuo
- Criar uma fonte de captura de tela e renderizar no preview Win32.
- Validar estabilidade, resolução, FPS, uso de CPU/RAM e frames perdidos.
- Testar em Windows 10 e 11, incluindo máquina com 8 GB de RAM.

### Etapa 4 — recursos progressivos
- Áudio e mixer.
- Gravação local MKV.
- Saída RTMP.
- Cenas e fontes adicionais.

## Critérios para aprovar ou abandonar

A prova de conceito só será aprovada se:
- compilar em CI sem depender de instalação manual na máquina do usuário;
- iniciar e encerrar o motor sem crash ou vazamento observável;
- carregar somente os módulos e DLLs necessários;
- permitir captura contínua e preview;
- permitir redistribuição legal dos binários e dependências;
- apresentar consumo mensurável compatível com a meta de hardware modesto.

Se a cadeia de build/empacotamento ficar excessivamente pesada, comparar uma alternativa baseada em FFmpeg + APIs nativas do Windows antes de comprometer o produto.

## Fontes consultadas

- OBS Studio — CMake do projeto: https://github.com/obsproject/obs-studio/blob/master/CMakeLists.txt
- OBS Studio — CMake do libobs: https://github.com/obsproject/obs-studio/blob/master/libobs/CMakeLists.txt
- OBS Studio — instruções oficiais de build no Windows: https://obsproject.com/wiki/Build-Instructions-For-Windows

## Estado atual do DartStream

O aplicativo ainda é uma fundação Win32 com captura estática de tela por clique. Nenhum componente libobs foi integrado. Os botões de gravação e transmissão continuam desabilitados.