# Diretrizes de desempenho

## Requisito

O DartStream é projetado para PCs com pelo menos 8 GB de RAM. Isso não garante operação fluida em qualquer computador: CPU, GPU, drivers, codecs, fontes e qualidade da conexão influenciam o resultado.

## Regras

1. Ativar câmera, captura, navegador e decodificadores somente quando solicitados.
2. Permitir desligar a pré-visualização.
3. Suspender fontes ocultas quando for seguro.
4. Uma plataforma por vez; sem multistream na primeira versão.
5. Começar com 720p/30 FPS.
6. Não carregar fonte de navegador por padrão.
7. Não manter serviços residentes desnecessários.
8. Não enviar telemetria.
9. Controlar tamanho de buffers e filas.
10. Detectar encoder de hardware e validar; fallback para software com preset conservador.

## Medições obrigatórias

- RAM ao abrir e em repouso.
- RAM com preview, captura de tela, webcam e áudio.
- CPU com e sem preview.
- Uso de GPU e encoder.
- Frames perdidos e estabilidade em gravação/transmissão.
- Testes em máquina de 8 GB, registrando hardware e Windows.

Não definir teto de RAM sem medições reproduzíveis. Não divulgar compatibilidade antes dos testes.
