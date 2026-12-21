const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('dartstream', {
  checkUpdate: () => ipcRenderer.invoke('update:check'),
  applyUpdate: () => ipcRenderer.invoke('update:apply'),
  start: target => ipcRenderer.invoke('stream:start', target),
  sendChunk: chunk => ipcRenderer.send('stream:chunk', chunk),
  stop: () => ipcRenderer.invoke('stream:stop'),
  onLog: callback => ipcRenderer.on('stream:log', (_e, value) => callback(value)),
  onEnded: callback => ipcRenderer.on('stream:ended', (_e, code) => callback(code)),
  onError: callback => ipcRenderer.on('stream:error', (_e, message) => callback(message))
});