/**
 * Native-Web Bridge Client (JavaScript <-> C++ WebView2)
 * Wraps window.chrome.webview.postMessage and incoming native events.
 */
(function (global) {
  'use strict';

  const listeners = new Set();

  function isWebViewAvailable() {
    return Boolean(global.chrome && global.chrome.webview);
  }

  function postToNative(payload) {
    if (!isWebViewAvailable()) {
      console.warn('[Bridge] WebView2 runtime not available. Payload:', payload);
      return false;
    }
    global.chrome.webview.postMessage(payload);
    return true;
  }

  if (isWebViewAvailable()) {
    global.chrome.webview.addEventListener('message', (event) => {
      const data = typeof event.data === 'string' ? JSON.parse(event.data) : event.data;
      listeners.forEach((handler) => {
        try {
          handler(data);
        } catch (err) {
          console.error('[Bridge] Listener error:', err);
        }
      });
    });
  }

  global.NativeBridge = {
    isAvailable: isWebViewAvailable,

    subscribe(handler) {
      listeners.add(handler);
      return () => listeners.delete(handler);
    },

    notifyReady() {
      return postToNative({ action: 'ready' });
    },

    login(username, password) {
      return postToNative({ action: 'login', username, password });
    },

    register(username, password, verifyPassword) {
      return postToNative({ action: 'register', username, password, verifyPassword });
    },

    connectToServer() {
      return postToNative({ action: 'connect' });
    },

    disconnectFromServer() {
      return postToNative({ action: 'disconnect' });
    },

    logout() {
      return postToNative({ action: 'logout' });
    },

    getFriends() {
      return postToNative({ action: 'getFriends' });
    },

    loadMessages(friendName) {
      return postToNative({ action: 'loadMessages', friendName });
    },

    sendMessage(receiver, content) {
      return postToNative({ action: 'sendMessage', receiver, content });
    }
  };
})(window);
