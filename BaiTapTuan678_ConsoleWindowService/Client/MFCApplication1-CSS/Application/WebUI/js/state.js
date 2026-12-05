/**
 * Client-side UI State Store
 * Keeps auth state, connection status, contacts list, unread counts, and chat history.
 */
(function (global) {
  'use strict';

  const state = {
    view: 'auth', // 'auth' | 'chat'
    authMode: 'login', // 'login' | 'register'
    authBusy: false,
    connectionStatus: 'disconnected', // 'disconnected' | 'connecting' | 'connected' | 'error'
    connectionDetail: 'Ready',
    currentUser: '',
    friends: [], // Array<{ name: string, online: boolean, unreadCount: number }>
    filterQuery: '',
    selectedFriend: '',
    messagesByFriend: Object.create(null), // friendName -> Array<{ sender, content, sentTime, isMe }>
    notification: null, // { sender: string, preview: string } | null
    chatError: ''
  };

  function getInitial(name) {
    if (!name || !name.trim()) return '?';
    return name.trim().charAt(0).toUpperCase();
  }

  function setFriends(serverFriends) {
    const unreadMap = new Map(state.friends.map((f) => [f.name, f.unreadCount || 0]));
    state.friends = serverFriends.map((f) => ({
      name: f.name,
      online: Boolean(f.online),
      unreadCount: f.name === state.selectedFriend ? 0 : (unreadMap.get(f.name) || 0)
    }));
  }

  function updatePresence(username, online) {
    const idx = state.friends.findIndex((f) => f.name === username);
    if (idx !== -1) {
      state.friends[idx].online = Boolean(online);
    }
  }

  function markUnreadAndPromote(sender) {
    const idx = state.friends.findIndex((f) => f.name === sender);
    if (idx !== -1) {
      const [item] = state.friends.splice(idx, 1);
      item.unreadCount = (item.unreadCount || 0) + 1;
      state.friends.unshift(item);
    } else {
      state.friends.unshift({ name: sender, online: true, unreadCount: 1 });
    }
  }

  function clearUnread(friendName) {
    const friend = state.friends.find((f) => f.name === friendName);
    if (friend) {
      friend.unreadCount = 0;
    }
  }

  function appendMessage(friendName, msg) {
    if (!state.messagesByFriend[friendName]) {
      state.messagesByFriend[friendName] = [];
    }
    state.messagesByFriend[friendName].push(msg);
  }

  function resetSession() {
    state.view = 'auth';
    state.currentUser = '';
    state.friends = [];
    state.filterQuery = '';
    state.selectedFriend = '';
    state.messagesByFriend = Object.create(null);
    state.notification = null;
    state.chatError = '';
  }

  global.AppState = {
    data: state,
    getInitial,
    setFriends,
    updatePresence,
    markUnreadAndPromote,
    clearUnread,
    appendMessage,
    resetSession
  };
})(window);
