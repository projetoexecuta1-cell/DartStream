const { app, BrowserWindow, ipcMain, desktopCapturer, session } = require('electron');
const path = require('path');
const { spawn } = require('child_process');

let win;
let ffmpeg = null;

function createWindow() {
  win = new BrowserWindow({
    width: 1100, height: 760, minWidth: 900, minHeight: 650,
    backgroundColor: '#101820',
    webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: true, nodeIntegration: false }
  });
  win.loadFile(path.join(__dirname, 'index.html'));
}

app.whenReady().then(() => {
  session.defaultSession.setDisplayMediaRequestHandler(async (_request, callback) => {
    const sources = await desktopCapturer.getSources({ types: ['screen'], thumbnailSize: { width: 320, height: 180 } });
    callback({ video: sources[0], audio: 'loopback' });
  }, { useSystemPicker: false });
  ipcMain.handle('stream:start', (_event, config) => {
    const target = config?.url;
    const videoBitrate = Number(config?.videoBitrate) || 2200;
    if (typeof target !== 'string' || !/^rtmps?:\/\//i.test(target)) throw new Error('Destino RTMP inválido.');
    if (ffmpeg) throw new Error('Já existe uma transmissão em andamento.');
    const binary = app.isPackaged ? path.join(process.resourcesPath, 'ffmpeg.exe') : require('ffmpeg-static');
    if (!binary) throw new Error('Executável FFmpeg não encontrado.');
    const args = [
      '-hide_banner', '-loglevel', 'warning', '-fflags', '+genpts',
      '-f', 'webm', '-i', 'pipe:0',
      '-map', '0:v:0', '-map', '0:a:0?',
      '-c:v', 'libx264', '-preset', 'ultrafast', '-tune', 'zerolatency',
      '-pix_fmt', 'yuv420p', '-r', '30', '-b:v', `${videoBitrate}k`, '-maxrate', `${Math.round(videoBitrate * 1.15)}k`, '-bufsize', `${videoBitrate * 2}k`,
      '-c:a', 'aac', '-b:a', '128k', '-ar', '44100',
      '-f', 'flv', target
    ];
    ffmpeg = spawn(binary, args, { windowsHide: true, stdio: ['pipe', 'ignore', 'pipe'] });
    ffmpeg.stderr.on('data', data => win?.webContents.send('stream:log', data.toString().slice(-1000)));
    ffmpeg.on('close', code => {
      ffmpeg = null;
      win?.webContents.send('stream:ended', code);
    });
    ffmpeg.on('error', err => {
      ffmpeg = null;
      win?.webContents.send('stream:error', err.message);
    });
    return { ok: true };
  });
  ipcMain.on('stream:chunk', (_event, buffer) => {
    if (ffmpeg?.stdin.writable) {
      const writable = ffmpeg.stdin.write(Buffer.from(buffer));
      if (!writable) win?.webContents.send('stream:backpressure');
    }
  });
  ipcMain.handle('stream:stop', () => {
    if (ffmpeg) { ffmpeg.stdin.end(); return { ok: true }; }
    return { ok: false };
  });
  createWindow();
});

app.on('before-quit', () => {
  if (ffmpeg) { try { ffmpeg.stdin.end(); } catch {} }
});
app.on('window-all-closed', () => { if (process.platform !== 'darwin') app.quit(); });