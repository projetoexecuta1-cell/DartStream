# Arquitetura do DartStream

## Estado atual

A fundação contém uma janela Win32 nativa compilada no GitHub Actions para Windows x64 e uma captura estática experimental por clique. Ainda não existe captura contínua, áudio, codificação, gravação ou transmissão integrada.

## Princípios

1. Construir um aplicativo próprio e pequeno; OBS é referência funcional, não dependência.
2. Priorizar PCs modestos, inicialmente Windows 10/11 x64 com 8 GB de RAM.
3. Não iniciar dispositivos ou fontes até serem solicitados.
4. Separar interface, captura, áudio, codificação, gravação e transporte.
5. Evitar cópias de frames, conversões de cor e filas desnecessárias.
6. Permitir desligar o preview.
7. Preferir APIs nativas e dependências pequenas.
8. Medir desempenho em hardware real; não prometer compatibilidade universal.

## Arquitetura proposta

- `app/`: ciclo de vida.
- `ui/`: Win32.
- `capture/`: Windows Graphics Capture / Desktop Duplication e câmera.
- `audio/`: WASAPI.
- `media/`: buffers, conversão de formato e composição mínima.
- `encoder/`: Media Foundation quando suportado; fallback de software controlado.
- `streaming/`: transporte RTMP, reconexão e perfis.
- `recording/`: mux e gravação MKV.
- `scenes/`: fontes, layout e transições simples.
- `settings/`: configurações locais.
- `diagnostics/`: detecção de hardware e logs locais de erro.
- `tests/`: testes unitários, integração e hardware.

## Estratégia de compatibilidade

- Detectar versão do Windows, resolução, dispositivos, codecs e encoder disponível.
- Usar codificação por hardware quando funcional e validada.
- Não presumir que toda GPU tenha encoder compatível.
- Fallback de software com resolução/FPS/bitrate reduzidos, se a CPU suportar.
- Se não houver capacidade suficiente, informar o usuário e impedir configuração inviável em vez de travar o PC.
- Começar com 720p/30 FPS e um único destino RTMP.

## Ordem de implementação

1. Captura contínua de tela e preview.
2. WASAPI: microfone e áudio do sistema.
3. Codificação H.264 e validação de hardware/software.
4. Gravação MKV.
5. Saída RTMP.
6. Cenas, webcams, imagens, vídeos e textos.
7. Ajuste adaptativo de qualidade e diagnóstico.

## Segurança e atualização

Chaves RTMP nunca devem aparecer nos logs. Armazenamento persistente será opcional e protegido pelo Windows. Atualizações serão manuais, com confirmação, e preservarão cenas e configurações. Não iniciar live automaticamente após crash.
