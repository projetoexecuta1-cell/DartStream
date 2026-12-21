const preview = document.getElementById('preview');
const capture = document.getElementById('capture');
const micButton = document.getElementById('mic');
const go = document.getElementById('go');
const stop = document.getElementById('stop');
const statusBox = document.getElementById('status');
let screenStream = null, micStream = null, mixedStream = null, recorder = null, audioContext = null;
let chunkQueue = Promise.resolve();
let isStopping = false;

function status(message) { statusBox.textContent = message; }
capture.onclick = async () => {
  try {
    screenStream?.getTracks().forEach(t => t.stop());
    screenStream = await navigator.mediaDevices.getDisplayMedia({ video: { frameRate: 30 }, audio: true });
    preview.srcObject = screenStream;
    screenStream.getVideoTracks()[0].addEventListener('ended', stopLive);
    go.disabled = false;
    status('Tela selecionada. Ative o microfone se desejar e configure o destino.');
  } catch (e) { status('Captura cancelada ou indisponível: ' + e.message); }
};
micButton.onclick = async () => {
  try {
    micStream?.getTracks().forEach(t => t.stop());
    micStream = await navigator.mediaDevices.getUserMedia({ audio: true, video: false });
    micButton.textContent = 'Microfone ativado';
    status('Microfone autorizado.');
  } catch (e) { status('Não foi possível acessar o microfone: ' + e.message); }
};
function makeTarget() {
  const server = document.getElementById('server').value.trim().replace(/\/$/, '');
  const key = document.getElementById('key').value.trim();
  if (!server || !key || !/^rtmps?:\/\//i.test(server)) throw new Error('Informe um endereço RTMP/RTMPS válido e a chave.');
  return server + '/' + key;
}
go.onclick = async () => {
  try {
    if (!screenStream) throw new Error('Selecione uma tela primeiro.');
    const target = makeTarget();
    mixedStream = new MediaStream([...screenStream.getVideoTracks()]);
    audioContext = new AudioContext();
    const destination = audioContext.createMediaStreamDestination();
    for (const stream of [screenStream, micStream].filter(Boolean)) {
      if (stream.getAudioTracks().length) {
        const source = audioContext.createMediaStreamSource(stream);
        source.connect(destination);
      }
    }
    destination.stream.getAudioTracks().forEach(t => mixedStream.addTrack(t));
    const bitrate = Number(document.getElementById('quality').value) || 2200;
    chunkQueue = Promise.resolve();
    isStopping = false;
    const started = await window.dartstream.start({ url: target, videoBitrate: bitrate });
    if (!started.ok) throw new Error('Não foi possível iniciar o motor de transmissão.');
    const mime = MediaRecorder.isTypeSupported('video/webm;codecs=vp8,opus') ? 'video/webm;codecs=vp8,opus' : 'video/webm';
    recorder = new MediaRecorder(mixedStream, { mimeType: mime, videoBitsPerSecond: Number(document.getElementById('quality').value) * 1000 });
    recorder.ondataavailable = event => {
      if (event.data.size) chunkQueue = chunkQueue.then(async () => {
        const buffer = await event.data.arrayBuffer();
        window.dartstream.sendChunk(buffer);
      }).catch(error => status('Falha ao enviar trecho de vídeo: ' + error.message));
    };
    recorder.onstop = async () => {
      await chunkQueue;
      await window.dartstream.stop();
      isStopping = false;
    };
    recorder.onerror = event => status('Erro no codificador do navegador: ' + event.error.message);
    recorder.start(1000);
    go.disabled = true; stop.disabled = false; capture.disabled = true;
    status('Transmissão iniciada. Confirme o sinal no painel da plataforma.');
  } catch (e) { status(e.message); }
};
async function stopLive() {
  if (isStopping) return;
  isStopping = true;
  if (recorder && recorder.state !== 'inactive') {
    recorder.stop();
    recorder = null;
  } else {
    try { await chunkQueue; await window.dartstream.stop(); } catch {}
    isStopping = false;
  }
  if (audioContext) { await audioContext.close(); audioContext = null; }
  stop.disabled = true; go.disabled = !screenStream; capture.disabled = false;
  status('Transmissão encerrada.');
}
stop.onclick = stopLive;
window.dartstream.onEnded(code => { stop.disabled = true; go.disabled = !screenStream; capture.disabled = false; status('O motor de transmissão encerrou (código ' + code + ').'); });
window.dartstream.onError(message => status('Falha no motor RTMP: ' + message));
window.dartstream.onLog(message => { if (/error|failed|invalid/i.test(message)) status(message); });