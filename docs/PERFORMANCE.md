# Diretrizes de desempenho — computadores com 8 GB de RAM

## Objetivo

O DartStream deve ser projetado para funcionar em computadores modestos com Windows 10/11 e pelo menos 8 GB de RAM. Isso é um requisito de projeto, não uma garantia de desempenho em qualquer máquina.

## Regras obrigatórias

1. **Inicialização sob demanda:** não iniciar câmera, captura, navegador ou decodificadores até que o usuário ative a fonte.
2. **Pré-visualização controlável:** permitir desligar a prévia para reduzir o trabalho de renderização.
3. **Fontes inativas:** suspender ou liberar recursos de fontes ocultas quando tecnicamente seguro.
4. **Uma plataforma por vez:** não implementar multistream na primeira versão.
5. **Perfil inicial conservador:** 1280×720, 30 FPS; perfil vertical 720×1280, 30 FPS.
6. **Sem navegador embutido por padrão:** fonte de navegador só deve ser carregada quando solicitada.
7. **Sem serviços residentes:** não iniciar com o Windows e não manter processos auxiliares permanentes sem necessidade.
8. **Sem telemetria:** não enviar métricas ou dados de uso.
9. **Controle de buffers:** evitar filas grandes de vídeo/áudio e cópias desnecessárias de frames.
10. **Codificação por hardware quando compatível:** detectar encoder disponível e validar estabilidade; usar software como alternativa, com presets conservadores.

## Orçamento de recursos

Não fixar um limite rígido de RAM antes de integrar libobs e medir o conjunto real. O consumo varia com drivers, fontes, resolução, codificador, câmera e plugins.

Medições mínimas por build:
- RAM em repouso após abrir.
- RAM com preview ativo.
- CPU com cena vazia e com captura de tela.
- CPU/RAM com webcam e áudio.
- Uso de GPU e encoder.
- Queda de frames e estabilidade durante gravação/transmissão.

## Critérios de aceite

Testar em uma máquina de 8 GB de RAM, CPU de entrada/antiga e GPU disponível. Registrar configuração de hardware, versão do Windows, fontes ativas, resolução, FPS, encoder e resultados. Não anunciar compatibilidade sem esses testes.
