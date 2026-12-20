# Arquitetura inicial do DartStream

## 1. Princípios

1. Usar libobs como motor de mídia; não reimplementar captura, composição ou codificação.
2. Manter a interface separada do motor de mídia.
3. Inicializar fontes somente quando necessárias.
4. Evitar processamento de fontes ocultas/inativas quando o libobs e a fonte permitirem.
5. Medir CPU, RAM e estabilidade em máquinas reais antes de declarar metas de desempenho.

## 2. Componentes previstos

- `app/`: inicialização e ciclo de vida.
- `ui/`: janela principal e controles Qt.
- `engine/`: integração com libobs.
- `scenes/`: cenas, fontes e transições.
- `audio/`: dispositivos, mixagem e filtros.
- `streaming/`: perfis RTMP, conexão e reconexão.
- `recording/`: gravação MKV e controle de pausa.
- `settings/`: configurações e persistência.
- `diagnostics/`: diagnóstico de hardware e desempenho.
- `resources/`: ícones, temas e recursos.
- `tests/`: testes automatizados e de integração.
- `installer/`: empacotamento Windows.

## 3. Interface e execução

A janela principal seguirá o Modelo A (compacto), com pré-visualização visível e opção de ocultá-la. A interface deverá permitir preparar cenas sem iniciar transmissão. O motor libobs será inicializado de forma controlada e as fontes pesadas serão ativadas sob demanda.

## 4. Perfis de vídeo iniciais

- Horizontal: 1280×720 a 30 FPS.
- Vertical: 720×1280 a 30 FPS.
- Áudio: configuração inicial de 128 kbps, sujeita a validação conforme o encoder e o destino.

## 5. Atualizações

O aplicativo consultará GitHub Releases quando o usuário solicitar. O download e a instalação exigirão confirmação. O atualizador deverá preservar configurações e cenas e validar o pacote antes de substituir a instalação.

## 6. Segurança

- Chaves RTMP não devem aparecer em logs.
- O armazenamento de chaves deverá ser opcional e protegido pelo Windows.
- Nenhuma transmissão será iniciada automaticamente após crash recovery.
- Logs devem conter apenas informações necessárias para diagnóstico.

## 7. Critérios de validação

Antes de uma versão ser considerada pronta, testar em Windows 10/11 x64, incluindo captura de tela e janela, webcams, áudio, cenas, RTMP, gravação MKV, recuperação após falha, instalação, versão portátil e uso em computador com 8 GB de RAM.

As metas de consumo de memória e CPU serão medidas, não presumidas.
