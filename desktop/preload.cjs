const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('desktop', { info: () => ipcRenderer.invoke('camp:info'), host: o => ipcRenderer.invoke('camp:host', o), stop: () => ipcRenderer.invoke('camp:stop'), full: v => ipcRenderer.invoke('app:full', v), quit: () => ipcRenderer.send('app:quit') });
