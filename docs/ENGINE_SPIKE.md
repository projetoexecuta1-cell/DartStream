# Plano do motor de mídia leve

**Decisão:** não usar libobs como motor principal. O OBS será apenas referência de funcionalidades. O DartStream terá um motor próprio, reduzido ao necessário.

## Objetivo realista

Construir um aplicativo funcional para uma faixa definida de computadores Windows, com baixo consumo e comportamento previsível. “Qualquer PC” não é uma especificação testável: versões do Windows, drivers, CPU, GPU e codecs variam. O primeiro alvo é Windows 10/11 x64, com 8 GB de RAM, sujeito a validação.

## Componentes propostos

| Função | Tecnologia candidata |
|---|---|
| Interface | Win32 |
| Captura de tela | Windows Graphics Capture / Desktop Duplication |
| Áudio | WASAPI |
| Codificação | Media Foundation, quando compatível |
| Fallback | Encoder de software com perfil econômico |
| Gravação | MKV por muxer enxuto |
| Transmissão | RTMP por componente pequeno e auditado |

A seleção final depende de prova de funcionamento, suporte do Windows, licenças, tamanho de distribuição e desempenho. Não adicionar FFmpeg ou outra biblioteca ampla por conveniência sem medir o custo e avaliar a licença.

## Prova de conceito — ordem obrigatória

### 1. Captura contínua
- Capturar um monitor continuamente.
- Exibir frames no preview.
- Tratar redimensionamento, mudança de resolução, bloqueio e desconexão.
- Evitar cópias e conversões de pixel desnecessárias.
- Medir CPU, RAM, GPU, FPS e frames perdidos.

### 2. Áudio
- Capturar microfone e áudio do sistema por WASAPI.
- Controles de volume e mute.
- Tratar troca/desconexão de dispositivos.

### 3. Codificação
- Detectar encoder H.264 de hardware via Media Foundation.
- Testar Intel, AMD e NVIDIA quando disponíveis.
- Testar fallback de software em CPU antiga.
- Definir perfis econômicos; não presumir que software H.264 em 720p/30 seja viável em todo processador antigo.

### 4. Gravação e transmissão
- Gravar MKV local.
- Implementar RTMP com uma única saída.
- Validar reconexão, encerramento limpo e integridade de arquivo.
- Nunca registrar chave de transmissão.

## Critérios de aprovação

- Build reproduzível em CI.
- Sem dependência de instalação manual de runtimes de desenvolvimento.
- Pacote de distribuição pequeno e com licenças identificadas.
- Captura contínua estável.
- Desempenho medido em PC de 8 GB e CPU antiga.
- Falhas de hardware tratadas sem congelar a interface.
- Não declarar compatibilidade com um hardware/Windows sem teste.

## Estado atual

Nenhum desses componentes está integrado. O DartStream ainda possui somente a fundação Win32 e captura estática experimental. Este documento substitui a proposta anterior de libobs como motor principal.
