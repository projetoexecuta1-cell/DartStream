const preview = document.getElementById('preview');
const capture = document.getElementById('capture');
const cameraButton = document.getElementById('camera');
const cameraPreview = document.getElementById('cameraPreview');
const micButton = document.getElementById('mic');
const go = document.getElementById('go');
const stop = document.getElementById('stop');
const statusBox = document.getElementById('status');
let screenStream = null, cameraStream = null, micStream = null, mixedStream = null, recorder = null, audioContext = null;
let chunkQueue = Promise.resolve();
let isStopping = false, drawFrame = null, canvasStream = null;

function status(message) { statusBox.textContent = message; }

function startCompositePreview() {
  const canvas = document.createElement('canvas');
  const ctx = canvas.getContext('2d');
  const screenVideo = document.createElement('video');
  screenVideo.muted = true;
  screenVideo.playsInline = true;
  screenVideo.srcObject = screenStream;
  screenVideo.play().catch(() => {});
  const draw = () => {
    if (!screenStream) return;
    if (screenVideo.readyState >= HTMLMediaElement.HAVE_CURRENT_DATA && screenVideo.videoWidth > 0) {
      const w = screenVideo.videoWidth;
      const h = screenVideo.videoHeight;
      if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
      ctx.drawImage(screenVideo, 0, 0, w, h);
    } else {
      drawFrame = requestAnimationFrame(draw);
      return;
    }
    const w = canvas.width, h = canvas.height;
    if (cameraStream && cameraPreview.readyState >= HTMLMediaElement.HAVE_CURRENT_DATA && cameraPreview.videoWidth > 0) {
      const cw = Math.round(w * 0.25), ch = Math.round(cw * 9 / 16);
      const x = w - cw - Math.round(w * 0.025), y = h - ch - Math.round(h * 0.025);
      ctx.save();
      ctx.fillStyle = '#ffffff';
      ctx.fillRect(x - 3, y - 3, cw + 6, ch + 6);
      ctx.drawImage(cameraPreview, x, y, cw, ch);
      ctx.restore();
    }
    drawFrame = requestAnimationFrame(draw);
  };
  canvasStream?.getTracks().forEach(t => t.stop());
  canvasStream = canvas.captureStream(30);
  preview.srcObject = canvasStream;
  preview.play().catch(() => {});
  draw();
}

capture.onclick = async () => {
  try {
    screenStream?.getTracks().forEach(t => t.stop());
    screenStream = await navigator.mediaDevices.getDisplayMedia({ video: { frameRate: 30 }, audio: true });
    startCompositePreview();
    screenStream.getVideoTracks()[0].addEventListener('ended', stopLive);
    go.disabled = false;
    status('Tela selecionada. Você pode ativar a câmera e o microfone.');
  } catch (e) { status('Captura cancelada ou indisponível: ' + e.message); }
};

cameraButton.onclick = async () => {
  try {
    if (cameraStream) {
      cameraStream.getTracks().forEach(t => t.stop());
      cameraStream = null;
      cameraPreview.srcObject = null;
      cameraButton.textContent = 'Ativar câmera';
      status('Câmera desligada.');
      return;
    }
    cameraStream = await navigator.mediaDevices.getUserMedia({ video: { width: { ideal: 1280 }, height: { ideal: 720 }, frameRate: { ideal: 30 } }, audio: false });
    cameraPreview.srcObject = cameraStream;
    await cameraPreview.play();
    cameraButton.textContent = 'Desligar câmera';
    status('Câmera ativada. A imagem aparecerá no canto inferior direito da transmissão.');
  } catch (e) {
    cameraStream = null;
    status('Não foi possível acessar a câmera: ' + e.message + '. Verifique as permissões do Windows.');
  }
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
    if (!canvasStream) startCompositePreview();
    mixedStream = new MediaStream([...canvasStream.getVideoTracks()]);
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
    recorder = new MediaRecorder(mixedStream, { mimeType: mime, videoBitsPerSecond: bitrate * 1000 });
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
