const { app, BrowserWindow, ipcMain, desktopCapturer, session } = require('electron');
const path = require('path');
const { spawn } = require('child_process');
const fs = require('fs');
const os = require('os');
const https = require('https');
const { pipeline } = require('stream');
const { promisify } = require('util');
const streamPipeline = promisify(pipeline);
const REPO = 'projetoexecuta1-cell/DartStream';
let updateInfo = null;

function getJson(url) { return new Promise((resolve, reject) => { https.get(url, { headers: { 'User-Agent': 'DartStream-Lite', 'Accept': 'application/vnd.github+json' } }, res => { if (res.statusCode >= 300 && res.statusCode < 400 && res.headers.location) return getJson(res.headers.location).then(resolve, reject); let data=''; res.setEncoding('utf8'); res.on('data', d => data += d); res.on('end', () => { try { resolve(JSON.parse(data)); } catch(e) { reject(e); } }); }).on('error', reject); }); }
function download(url, file) { return new Promise((resolve, reject) => { https.get(url, { headers: { 'User-Agent': 'DartStream-Lite' } }, res => { if (res.statusCode >= 300 && res.statusCode < 400 && res.headers.location) return download(res.headers.location, file).then(resolve, reject); if (res.statusCode !== 200) return reject(new Error('Download da atualização falhou: HTTP ' + res.statusCode)); streamPipeline(res, fs.createWriteStream(file)).then(resolve, reject); }).on('error', reject); }); }
async function checkUpdate() { const release = await getJson('https://api.github.com/repos/' + REPO + '/releases/latest'); const asset = (release.assets || []).find(a => a.name === 'DartStream-Lite-Portable.zip'); if (!asset) throw new Error('Pacote portátil não encontrado na última versão publicada.'); return { version: String(release.tag_name || '').replace(/^v/, ''), url: asset.browser_download_url, current: app.getVersion() }; }
async function applyUpdate(url) { if (!app.isPackaged) throw new Error('Atualização automática disponível somente na versão portátil compilada.'); const appDir = path.dirname(process.execPath); const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'dartstream-update-')); const zip = path.join(temp, 'update.zip'); const stage = path.join(temp, 'stage'); await download(url, zip); fs.mkdirSync(stage); const ps = `Expand-Archive -LiteralPath '${zip.replace(/'/g,"''")}' -DestinationPath '${stage.replace(/'/g,"''")}' -Force; $src='${stage.replace(/'/g,"''")}'; $dst='${appDir.replace(/'/g,"''")}'; while (Get-Process -Id ${process.pid} -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 1 }; Copy-Item -Path (Join-Path $src '*') -Destination $dst -Recurse -Force; Start-Process (Join-Path $dst 'DartStream Lite.exe'); Remove-Item '${temp.replace(/'/g,"''")}' -Recurse -Force`; const script=path.join(temp,'update.ps1'); fs.writeFileSync(script,ps,'utf8'); const child=spawn('powershell.exe',['-NoProfile','-ExecutionPolicy','Bypass','-File',script],{detached:true,stdio:'ignore',windowsHide:true}); child.unref(); app.quit(); }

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
  ipcMain.handle('update:check', async () => { updateInfo = await checkUpdate(); return updateInfo; });
  ipcMain.handle('update:apply', async () => { if (!updateInfo?.url) throw new Error('Verifique atualizações antes de atualizar.'); await applyUpdate(updateInfo.url); return { ok: true }; });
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