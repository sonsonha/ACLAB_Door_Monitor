// WebSocket (ES5-compatible)
var gateway = 'ws://' + window.location.hostname + '/ws';
var websocket = null;
var failCount = 0;
var lockUntil = 0; // timestamp ms when next attempt allowed

window.addEventListener('load', function(){
  initWebSocket();
  wireLogin();
  wireUI();
  updateConnectionStatus('connecting');
});

function initWebSocket(){
  try{
    websocket = new WebSocket(gateway);
    websocket.onopen  = function(){ console.log('WS opened'); updateConnectionStatus('ok'); };
    websocket.onclose = function(){ console.log('WS closed'); updateConnectionStatus('offline'); setTimeout(initWebSocket, 1500); };
    websocket.onmessage = function(evt){
      handleWSMessage(evt.data);
    };
  }catch(e){ console.warn('WS init error', e); updateConnectionStatus('offline'); }
}

function wsSend(obj){
  var s = (typeof obj === 'string') ? obj : JSON.stringify(obj);
  if (websocket && websocket.readyState === WebSocket.OPEN) {
    websocket.send(s);
  } else {
    console.warn('WS not ready, skipping send');
  }
}

function wireUI(){
  var showLogin = document.getElementById('showLogin');
  var modal = document.getElementById('loginModal');
  var closeLogin = document.getElementById('closeLogin');
  var cancel = document.getElementById('pwdCancel');

  if (showLogin) showLogin.addEventListener('click', function(){ openModal(); });

  if (closeLogin) closeLogin.addEventListener('click', function(){ closeModal(); });
  if (cancel) cancel.addEventListener('click', function(){ closeModal(); });

  // close on Escape
  document.addEventListener('keydown', function(e){
    if (e.key === 'Escape') closeModal();
  });
}

function openModal(){
  var modal = document.getElementById('loginModal');
  modal.setAttribute('aria-hidden', 'false');
  // focus input
  setTimeout(function(){ var input = document.getElementById('pwdInput'); if (input) input.focus(); }, 120);
}

function closeModal(){
  var modal = document.getElementById('loginModal');
  modal.setAttribute('aria-hidden', 'true');
  var msg = document.getElementById('loginMsg'); if (msg) msg.textContent = '';
  var submit = document.getElementById('pwdSubmit'); if (submit) submit.disabled = false;
}

// Connect UI with login logic
function wireLogin(){
  var input = document.getElementById('pwdInput');
  var btn = document.getElementById('pwdSubmit');
  var msg = document.getElementById('loginMsg');

  if (!btn || !input) return;

  // Enter to submit
  input.addEventListener('keydown', function(e){
    if (e.key === 'Enter') { btn.click(); }
  });

  btn.addEventListener('click', function(){
    var now = Date.now();
    if (lockUntil && now < lockUntil) {
      msg.textContent = 'Tạm khóa do nhiều lần nhập sai. Vui lòng thử lại sau.';
      return;
    }

    var pwd = input.value || '';
    if (pwd.length < 1) {
      msg.textContent = 'Vui lòng nhập mật khẩu';
      return;
    }

    // Disable UI while waiting
    btn.disabled = true;
    msg.textContent = 'Đang xác thực...';

    // Send auth request
    wsSend({ page: 'auth', value: { password: pwd } });

    // timeout fallback in 4s
    setTimeout(function(){
      if (btn.disabled) {
        btn.disabled = false;
        msg.textContent = 'Không nhận được phản hồi. Vui lòng thử lại.';
      }
    }, 4000);
  });
}

// update connection status pill
function updateConnectionStatus(state){
  var pill = document.getElementById('connStatus');
  if (!pill) return;
  pill.className = 'status-pill';
  if (state === 'ok') { pill.textContent = 'Kết nối: sẵn sàng'; pill.classList.add('ok'); }
  else if (state === 'connecting') { pill.textContent = 'Đang kết nối...'; pill.classList.add('off'); }
  else { pill.textContent = 'Không kết nối'; pill.classList.add('warn'); }
}

// Handle WS replies
function handleWSMessage(raw){
  var msg = document.getElementById('loginMsg');
  var modal = document.getElementById('loginModal');
  var input = document.getElementById('pwdInput');
  var showLogin = document.getElementById('showLogin');

  try {
    var data = (typeof raw === 'string') ? JSON.parse(raw) : raw;
  } catch(e) {
    console.log('WS RX non-json', raw);
    return;
  }

  // Expect server to reply with { status: 'ok'|'error', page:'auth', reason?:... }
  if (data.page === 'auth') {
    var status = data.status || 'error';
    if (status === 'ok') {
      // success: visual unlock, close modal
      msg.textContent = 'Mật khẩu hợp lệ — mở cửa...';
      failCount = 0;

      // show pulsing animation on primary button briefly
      if (showLogin) {
        showLogin.classList.add('pulsing');
        setTimeout(function(){ showLogin.classList.remove('pulsing'); }, 1100);
      }

      // clear input and hide modal shortly
      setTimeout(function(){
        if (input) input.value = '';
        closeModal();
      }, 700);

    } else {
      // fail
      failCount++;
      var reason = data.reason || 'Mật khẩu không đúng';
      msg.textContent = reason;

      // temporary lockout after 3 fails (client-side)
      if (failCount >= 3) {
        var lockSec = 30; // 30s lock (client-side hint)
        lockUntil = Date.now() + lockSec * 1000;
        msg.textContent = 'Nhập sai nhiều lần. Khóa ' + lockSec + ' giây.';
      }

      // re-enable button
      var btn = document.getElementById('pwdSubmit');
      if (btn) btn.disabled = false;
    }
  }
}
