/**
 * DOM Rendering Layer — All dynamic text rendered via textContent (XSS-safe).
 */
(function (global) {
  'use strict';

  const dom = {
    authView: document.getElementById('auth-view'),
    chatView: document.getElementById('chat-view'),

    tabLogin: document.getElementById('tab-login'),
    tabRegister: document.getElementById('tab-register'),
    loginForm: document.getElementById('login-form'),
    registerForm: document.getElementById('register-form'),
    authAlert: document.getElementById('auth-alert'),
    authAlertIcon: document.getElementById('auth-alert-icon'),
    authAlertText: document.getElementById('auth-alert-text'),
    btnLoginSubmit: document.getElementById('btn-login-submit'),
    btnRegisterSubmit: document.getElementById('btn-register-submit'),

    currentUserAvatar: document.getElementById('current-user-avatar'),
    currentUserName: document.getElementById('current-user-name'),
    currentUserStatus: document.getElementById('current-user-status'),
    connectionPill: document.getElementById('connection-pill'),
    connectionDetail: document.getElementById('connection-detail'),
    btnToggleConn: document.getElementById('btn-toggle-connection'),
    toggleConnIcon: document.getElementById('toggle-conn-icon'),
    toggleConnLabel: document.getElementById('toggle-conn-label'),

    friendSearch: document.getElementById('friend-search'),
    friendCount: document.getElementById('friend-count'),
    friendList: document.getElementById('friend-list'),

    activePeerAvatar: document.getElementById('active-peer-avatar'),
    activePeerInitial: document.getElementById('active-peer-initial'),
    activePeerDot: document.getElementById('active-peer-dot'),
    activePeerName: document.getElementById('active-peer-name'),
    activePeerStatus: document.getElementById('active-peer-status'),

    notiBanner: document.getElementById('notification-banner'),
    notiText: document.getElementById('notification-text'),
    errorBanner: document.getElementById('chat-error-banner'),
    errorText: document.getElementById('chat-error-text'),

    chatMessages: document.getElementById('chat-messages'),
    messageInput: document.getElementById('message-input'),
    btnSend: document.getElementById('btn-send')
  };

  const STATUS_LABELS = {
    connected: 'Connected',
    connecting: 'Connecting...',
    disconnected: 'Offline',
    error: 'Connection lost'
  };

  function showAuthAlert(type, message) {
    if (!message) {
      dom.authAlert.classList.add('is-hidden');
      dom.authAlertText.textContent = '';
      return;
    }
    dom.authAlert.classList.remove('is-hidden', 'alert--error', 'alert--success');
    dom.authAlert.classList.add(type === 'success' ? 'alert--success' : 'alert--error');
    dom.authAlertIcon.setAttribute('href', type === 'success' ? 'assets/icons.svg#icon-check' : 'assets/icons.svg#icon-alert');
    dom.authAlertText.textContent = message;
  }

  function renderView() {
    const s = global.AppState.data;
    const isAuth = s.view === 'auth';
    dom.authView.classList.toggle('is-hidden', !isAuth);
    dom.chatView.classList.toggle('is-hidden', isAuth);

    if (!isAuth) {
      dom.currentUserName.textContent = s.currentUser;
      dom.currentUserAvatar.textContent = global.AppState.getInitial(s.currentUser);
    }
  }

  function renderAuthMode() {
    const s = global.AppState.data;
    const isLogin = s.authMode === 'login';
    dom.tabLogin.classList.toggle('is-active', isLogin);
    dom.tabLogin.setAttribute('aria-selected', String(isLogin));
    dom.tabRegister.classList.toggle('is-active', !isLogin);
    dom.tabRegister.setAttribute('aria-selected', String(!isLogin));

    dom.loginForm.classList.toggle('is-hidden', !isLogin);
    dom.registerForm.classList.toggle('is-hidden', isLogin);

    dom.btnLoginSubmit.disabled = s.authBusy;
    dom.btnRegisterSubmit.disabled = s.authBusy;
    dom.btnLoginSubmit.textContent = s.authBusy ? 'Signing in...' : 'Sign In';
    dom.btnRegisterSubmit.textContent = s.authBusy ? 'Creating account...' : 'Create Account';
  }

  function renderConnectionStatus() {
    const s = global.AppState.data;
    dom.connectionPill.setAttribute('data-status', s.connectionStatus);
    dom.connectionPill.textContent = STATUS_LABELS[s.connectionStatus] || s.connectionStatus;
    dom.connectionDetail.textContent = s.connectionDetail || '';

    const isConnected = s.connectionStatus === 'connected';
    const isConnecting = s.connectionStatus === 'connecting';

    if (dom.currentUserStatus) {
      dom.currentUserStatus.textContent = isConnected ? 'Online' : (isConnecting ? 'Connecting...' : 'Offline');
    }

    dom.btnToggleConn.disabled = isConnecting;
    if (isConnected) {
      dom.toggleConnLabel.textContent = 'Disconnect';
      dom.toggleConnIcon.setAttribute('href', 'assets/icons.svg#icon-unplug');
    } else {
      dom.toggleConnLabel.textContent = 'Reconnect';
      dom.toggleConnIcon.setAttribute('href', 'assets/icons.svg#icon-plug');
    }

    renderComposerState();
  }

  function renderFriends(onSelectFriend) {
    const s = global.AppState.data;
    const query = s.filterQuery.trim().toLowerCase();
    const filtered = s.friends.filter((f) => f.name.toLowerCase().includes(query));

    dom.friendCount.textContent = String(s.friends.length);
    dom.friendList.textContent = '';

    if (filtered.length === 0) {
      const empty = document.createElement('div');
      empty.className = 'empty-state';
      empty.style.padding = '24px 12px';
      const msg = document.createElement('p');
      msg.className = 'empty-state__desc';
      msg.textContent = s.friends.length === 0 ? 'No contacts yet.' : 'No contacts found.';
      empty.appendChild(msg);
      dom.friendList.appendChild(empty);
      return;
    }

    filtered.forEach((friend) => {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'friend-item' + (friend.name === s.selectedFriend ? ' is-active' : '');
      btn.setAttribute('role', 'option');
      btn.setAttribute('aria-selected', String(friend.name === s.selectedFriend));

      const main = document.createElement('div');
      main.className = 'friend-item__main';

      const avatar = document.createElement('div');
      avatar.className = 'avatar avatar--accent';
      avatar.textContent = global.AppState.getInitial(friend.name);

      const dot = document.createElement('span');
      dot.className = 'presence-dot' + (friend.online ? ' is-online' : '');
      avatar.appendChild(dot);

      const textWrap = document.createElement('div');
      textWrap.className = 'friend-item__text';

      const nameEl = document.createElement('span');
      nameEl.className = 'friend-item__name';
      nameEl.textContent = friend.name;

      const statusEl = document.createElement('span');
      statusEl.className = 'friend-item__status' + (friend.online ? ' is-online' : '');
      statusEl.textContent = friend.online ? 'Online' : 'Offline';

      textWrap.appendChild(nameEl);
      textWrap.appendChild(statusEl);
      main.appendChild(avatar);
      main.appendChild(textWrap);
      btn.appendChild(main);

      if (friend.unreadCount > 0) {
        const badge = document.createElement('span');
        badge.className = 'unread-badge';
        badge.textContent = String(friend.unreadCount);
        badge.setAttribute('aria-label', `${friend.unreadCount} unread messages`);
        btn.appendChild(badge);
      }

      btn.addEventListener('click', () => onSelectFriend(friend.name));
      dom.friendList.appendChild(btn);
    });
  }

  function renderActivePeerHeader() {
    const s = global.AppState.data;
    if (!s.selectedFriend) {
      dom.activePeerAvatar.classList.add('is-hidden');
      dom.activePeerName.textContent = 'Select a conversation';
      dom.activePeerStatus.textContent = 'Choose a contact on the left to start chatting';
      return;
    }

    const friend = s.friends.find((f) => f.name === s.selectedFriend);
    const isOnline = Boolean(friend && friend.online);

    dom.activePeerAvatar.classList.remove('is-hidden');
    dom.activePeerInitial.textContent = global.AppState.getInitial(s.selectedFriend);
    dom.activePeerDot.classList.toggle('is-online', isOnline);
    dom.activePeerName.textContent = s.selectedFriend;
    dom.activePeerStatus.textContent = isOnline ? 'Online' : 'Offline';
  }

  function createMessageNode(msg) {
    const row = document.createElement('article');
    row.className = 'message-row ' + (msg.isMe ? 'message-row--out' : 'message-row--in');

    const meta = document.createElement('div');
    meta.className = 'message-meta';
    const senderLabel = msg.isMe ? 'You' : msg.sender;
    meta.textContent = msg.sentTime ? `${senderLabel} · ${msg.sentTime}` : senderLabel;

    const bubble = document.createElement('div');
    bubble.className = 'message-bubble';
    bubble.textContent = msg.content;

    row.appendChild(meta);
    row.appendChild(bubble);
    return row;
  }

  function renderMessages() {
    const s = global.AppState.data;
    dom.chatMessages.textContent = '';

    if (!s.selectedFriend) {
      const empty = document.createElement('div');
      empty.className = 'empty-state';
      empty.innerHTML =
        '<div class="empty-state__icon" aria-hidden="true"><svg class="icon icon--lg"><use href="assets/icons.svg#icon-chat"></use></svg></div>' +
        '<h3 class="empty-state__title">No conversation selected</h3>' +
        '<p class="empty-state__desc">Pick a contact from the sidebar to view message history and start chatting.</p>';
      dom.chatMessages.appendChild(empty);
      return;
    }

    const list = s.messagesByFriend[s.selectedFriend] || [];
    if (list.length === 0) {
      const empty = document.createElement('div');
      empty.className = 'empty-state';
      const title = document.createElement('h3');
      title.className = 'empty-state__title';
      title.textContent = `Start chatting with ${s.selectedFriend}`;
      const desc = document.createElement('p');
      desc.className = 'empty-state__desc';
      desc.textContent = 'No messages yet. Say hello!';
      empty.appendChild(title);
      empty.appendChild(desc);
      dom.chatMessages.appendChild(empty);
      return;
    }

    const frag = document.createDocumentFragment();
    list.forEach((msg) => frag.appendChild(createMessageNode(msg)));
    dom.chatMessages.appendChild(frag);
    dom.chatMessages.scrollTop = dom.chatMessages.scrollHeight;
  }

  function appendSingleMessage(msg) {
    const empty = dom.chatMessages.querySelector('.empty-state');
    if (empty) {
      dom.chatMessages.textContent = '';
    }
    dom.chatMessages.appendChild(createMessageNode(msg));
    dom.chatMessages.scrollTop = dom.chatMessages.scrollHeight;
  }

  function renderComposerState() {
    const s = global.AppState.data;
    const canSend = s.connectionStatus === 'connected' && Boolean(s.selectedFriend);
    dom.messageInput.disabled = !canSend;
    dom.btnSend.disabled = !canSend;
    if (!s.selectedFriend) {
      dom.messageInput.placeholder = 'Select a contact to start messaging...';
    } else if (s.connectionStatus !== 'connected') {
      dom.messageInput.placeholder = 'Offline — click Reconnect to resume messaging...';
    } else {
      dom.messageInput.placeholder = `Message ${s.selectedFriend}...`;
    }
  }

  function renderBanners() {
    const s = global.AppState.data;
    if (s.notification) {
      dom.notiBanner.classList.remove('is-hidden');
      dom.notiText.textContent = `New message from ${s.notification.sender}: ${s.notification.preview}`;
    } else {
      dom.notiBanner.classList.add('is-hidden');
    }

    if (s.chatError) {
      dom.errorBanner.classList.remove('is-hidden');
      dom.errorText.textContent = s.chatError;
    } else {
      dom.errorBanner.classList.add('is-hidden');
    }
  }

  global.AppUI = {
    dom,
    showAuthAlert,
    renderView,
    renderAuthMode,
    renderConnectionStatus,
    renderFriends,
    renderActivePeerHeader,
    renderMessages,
    appendSingleMessage,
    renderComposerState,
    renderBanners
  };
})(window);
