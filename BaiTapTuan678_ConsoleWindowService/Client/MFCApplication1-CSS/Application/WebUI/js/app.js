/**
 * Application Controller — Wires UI interactions to NativeBridge & handles C++ events.
 */
(function (global) {
  'use strict';

  const { NativeBridge, AppState, AppUI } = global;
  const s = AppState.data;

  function selectFriend(friendName) {
    if (!friendName) return;
    s.selectedFriend = friendName;
    AppState.clearUnread(friendName);

    if (s.notification && s.notification.sender === friendName) {
      s.notification = null;
    }

    AppUI.renderFriends(selectFriend);
    AppUI.renderActivePeerHeader();
    AppUI.renderComposerState();
    AppUI.renderBanners();

    NativeBridge.loadMessages(friendName);
    AppUI.dom.messageInput.focus();
  }

  function handleNativeEvent(evt) {
    if (!evt || !evt.type) return;

    switch (evt.type) {
      case 'init':
        s.connectionStatus = evt.status || 'disconnected';
        AppUI.renderView();
        AppUI.renderConnectionStatus();
        break;

      case 'authResult':
        s.authBusy = false;
        if (evt.mode === 'login') {
          if (evt.ok) {
            s.currentUser = evt.username;
            s.view = 'chat';
            s.chatError = '';
            AppUI.showAuthAlert('', '');
            AppUI.renderView();
            AppUI.renderAuthMode();
            AppUI.renderConnectionStatus();
            AppUI.renderActivePeerHeader();
            AppUI.renderMessages();
          } else {
            AppUI.renderAuthMode();
            AppUI.showAuthAlert('error', evt.message || 'Sign in failed.');
          }
        } else if (evt.mode === 'register') {
          if (evt.ok) {
            s.authMode = 'login';
            AppUI.renderAuthMode();
            AppUI.showAuthAlert('success', evt.message || 'Account created successfully.');
            document.getElementById('login-username').value = evt.username || '';
            document.getElementById('login-password').value = '';
            document.getElementById('login-password').focus();
          } else {
            AppUI.renderAuthMode();
            AppUI.showAuthAlert('error', evt.message || 'Could not create account.');
          }
        }
        break;

      case 'connectionStatus':
        s.connectionStatus = evt.status || 'disconnected';
        s.connectionDetail = evt.detail || '';
        if (evt.status === 'connected') {
          s.chatError = '';
        } else if (evt.status === 'error' && s.view === 'chat') {
          s.chatError = evt.detail || 'Connection lost.';
        }
        AppUI.renderConnectionStatus();
        AppUI.renderBanners();
        break;

      case 'friendsList':
        if (evt.currentUser) {
          s.currentUser = evt.currentUser;
        }
        AppState.setFriends(evt.friends || []);
        AppUI.renderView();
        AppUI.renderFriends(selectFriend);
        AppUI.renderActivePeerHeader();
        break;

      case 'chatHistory':
        s.messagesByFriend[evt.friendName] = evt.messages || [];
        if (s.selectedFriend === evt.friendName) {
          AppUI.renderMessages();
        }
        break;

      case 'messageReceived': {
        const msg = {
          sender: evt.sender,
          content: evt.content,
          sentTime: evt.sentTime,
          isMe: false
        };
        AppState.appendMessage(evt.sender, msg);

        if (s.selectedFriend === evt.sender) {
          AppUI.appendSingleMessage(msg);
        } else {
          AppState.markUnreadAndPromote(evt.sender);
          s.notification = { sender: evt.sender, preview: evt.content };
          AppUI.renderFriends(selectFriend);
          AppUI.renderBanners();
        }
        break;
      }

      case 'messageSent': {
        const msg = {
          sender: evt.sender,
          content: evt.content,
          sentTime: evt.sentTime,
          isMe: true
        };
        AppState.appendMessage(evt.receiver, msg);
        if (s.selectedFriend === evt.receiver) {
          AppUI.appendSingleMessage(msg);
        }
        break;
      }

      case 'presenceChanged':
        AppState.updatePresence(evt.username, evt.online);
        AppUI.renderFriends(selectFriend);
        if (s.selectedFriend === evt.username) {
          AppUI.renderActivePeerHeader();
        }
        break;

      case 'loggedOut':
        AppState.resetSession();
        AppUI.renderView();
        AppUI.renderAuthMode();
        AppUI.showAuthAlert('', '');
        document.getElementById('login-password').value = '';
        document.getElementById('login-username').focus();
        break;

      case 'error':
        if (s.view === 'auth') {
          s.authBusy = false;
          AppUI.renderAuthMode();
          AppUI.showAuthAlert('error', evt.message || 'An unexpected error occurred.');
        } else {
          s.chatError = evt.message || 'An unexpected error occurred.';
          AppUI.renderBanners();
        }
        break;
    }
  }

  function bindDomEvents() {
    AppUI.dom.tabLogin.addEventListener('click', () => {
      s.authMode = 'login';
      AppUI.showAuthAlert('', '');
      AppUI.renderAuthMode();
      document.getElementById('login-username').focus();
    });

    AppUI.dom.tabRegister.addEventListener('click', () => {
      s.authMode = 'register';
      AppUI.showAuthAlert('', '');
      AppUI.renderAuthMode();
      document.getElementById('reg-username').focus();
    });

    AppUI.dom.loginForm.addEventListener('submit', (e) => {
      e.preventDefault();
      const username = document.getElementById('login-username').value.trim();
      const password = document.getElementById('login-password').value;
      if (!username || !password) {
        AppUI.showAuthAlert('error', 'Please enter your username and password.');
        return;
      }
      s.authBusy = true;
      AppUI.showAuthAlert('', '');
      AppUI.renderAuthMode();
      NativeBridge.login(username, password);
    });

    AppUI.dom.registerForm.addEventListener('submit', (e) => {
      e.preventDefault();
      const username = document.getElementById('reg-username').value.trim();
      const password = document.getElementById('reg-password').value;
      const verify = document.getElementById('reg-verify').value;
      if (!username || !password || !verify) {
        AppUI.showAuthAlert('error', 'Please fill in all fields.');
        return;
      }
      if (password !== verify) {
        AppUI.showAuthAlert('error', 'Passwords do not match.');
        return;
      }
      s.authBusy = true;
      AppUI.showAuthAlert('', '');
      AppUI.renderAuthMode();
      NativeBridge.register(username, password, verify);
    });

    AppUI.dom.friendSearch.addEventListener('input', (e) => {
      s.filterQuery = e.target.value || '';
      AppUI.renderFriends(selectFriend);
    });

    document.getElementById('btn-refresh-friends').addEventListener('click', () => {
      if (s.connectionStatus === 'connected') {
        NativeBridge.getFriends();
      }
    });

    AppUI.dom.btnToggleConn.addEventListener('click', () => {
      if (s.connectionStatus === 'connected') {
        NativeBridge.disconnectFromServer();
      } else {
        NativeBridge.connectToServer();
      }
    });

    document.getElementById('btn-logout').addEventListener('click', () => {
      NativeBridge.logout();
    });

    document.getElementById('composer-form').addEventListener('submit', (e) => {
      e.preventDefault();
      const content = AppUI.dom.messageInput.value.trim();
      if (!content || !s.selectedFriend || s.connectionStatus !== 'connected') {
        return;
      }
      if (content.includes('|')) {
        s.chatError = "Messages cannot contain the '|' character.";
        AppUI.renderBanners();
        return;
      }
      NativeBridge.sendMessage(s.selectedFriend, content);
      AppUI.dom.messageInput.value = '';
      AppUI.dom.messageInput.focus();
    });

    const notiClick = document.getElementById('notification-click-area');
    const openNotiSender = () => {
      if (s.notification && s.notification.sender) {
        selectFriend(s.notification.sender);
      }
    };
    notiClick.addEventListener('click', openNotiSender);
    notiClick.addEventListener('keydown', (e) => {
      if (e.key === 'Enter' || e.key === ' ') {
        e.preventDefault();
        openNotiSender();
      }
    });

    document.getElementById('btn-dismiss-noti').addEventListener('click', () => {
      s.notification = null;
      AppUI.renderBanners();
    });

    document.getElementById('btn-dismiss-error').addEventListener('click', () => {
      s.chatError = '';
      AppUI.renderBanners();
    });
  }

  function init() {
    bindDomEvents();
    NativeBridge.subscribe(handleNativeEvent);
    AppUI.renderView();
    AppUI.renderAuthMode();
    AppUI.renderConnectionStatus();
    NativeBridge.notifyReady();
  }

  document.addEventListener('DOMContentLoaded', init);
})(window);
