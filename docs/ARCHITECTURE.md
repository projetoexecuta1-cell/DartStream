# Arquitetura do DartStream

## Estado atual

A fundação contém uma janela Win32 nativa compilada no GitHub Actions para Windows x64. Não existe ainda motor de captura, áudio, codificação, gravação ou transmissão integrado.

## Princípios de engenharia

1. Priorizar funcionamento previsível em PCs com 8 GB de RAM.
2. Não inicializar dispositivos ou fontes antes de serem solicitados.
3. Separar interface, captura, áudio, codificação, gravação e transmissão.
4. Evitar cópias desnecessárias de frames e filas grandes.
5. Permitir desligar a pré-visualização.
6. Medir o consumo real em máquinas modestas antes de definir limites ou prometer desempenho.

## Componentes previstos

- `app/`: ciclo de vida da aplicação.
- `ui/`: interface compacta Win32.
- `capture/`: captura de tela, janela e câmera.
- `audio/`: captura e mixagem de áudio.
- `media/`: composição e codificação.
- `streaming/`: RTMP, reconexão e perfis.
- `recording/`: gravação MKV.
- `scenes/`: cenas, fontes e transições.
- `settings/`: configurações e persistência.
- `diagnostics/`: diagnóstico e telemetria local opt-in não prevista; logs somente de erro.
- `tests/`: testes automatizados e de integração.

## Decisão do motor de mídia

A escolha final entre libobs e componentes nativos/FFmpeg será feita após um protótipo de integração compilável. Critérios: suporte de captura e codificação, dependências distribuíveis, licença, manutenção, consumo e compatibilidade com Windows 10/11. Não anunciar recursos antes de sua integração e teste.

## Perfis iniciais

- Horizontal: 1280×720 a 30 FPS.
- Vertical: 720×1280 a 30 FPS.
- Áudio: alvo inicial de 128 kbps, sujeito ao encoder e à plataforma.

## Atualização

O aplicativo deverá consultar GitHub Releases sob comando do usuário. Download e instalação exigirão confirmação e preservação de configurações e cenas.

## Validação

Testar Windows 10/11 x64, captura de tela/janela, webcams, áudio, cenas, RTMP, MKV, recuperação após falha, instalação e versão portátil. Incluir testes numa máquina de 8 GB de RAM e registrar CPU, RAM, GPU, encoder, resolução, FPS e frames perdidos.
