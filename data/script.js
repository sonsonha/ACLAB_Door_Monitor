// WebSocket (ES5-compatible)
var gateway = 'ws://' + window.location.hostname + '/ws';
var websocket = null;

window.addEventListener('load', function(){
  initWebSocket();
  wireDoorButton();
});

function initWebSocket(){
  try{
    websocket = new WebSocket(gateway);
    websocket.onopen  = function(){ console.log('WS opened'); };
    websocket.onclose = function(){ console.log('WS closed'); setTimeout(initWebSocket, 1500); };
    websocket.onmessage = function(evt){
      // If you broadcast state back, you could update UI here
      // console.log('RX:', evt.data);
    };
  }catch(e){ console.warn('WS init error', e); }
}

function wsSend(obj){
  var s = (typeof obj === 'string') ? obj : JSON.stringify(obj);
  if (websocket && websocket.readyState === WebSocket.OPEN) {
    websocket.send(s);
  } else {
    console.warn('WS not ready, skipping send');
  }
}

// ---- Door button logic (GPIO 46) ----
function wireDoorButton(){
  var btn = document.getElementById('openDoorBtn');
  if (!btn) return;

  btn.addEventListener('click', function(){
    // Prevent spamming while pulsing
    if (btn.disabled) return;

    // Visual: ON
    btn.classList.add('pulsing');
    btn.disabled = true;

    // Send ON to device
    wsSend({
      page: 'device',
      value: { name: "Open Door", gpio: 46, status: 'ON' }
    });

    // Auto OFF after 2 seconds
    setTimeout(function(){
      wsSend({
        page: 'device',
        value: { name: "Open Door", gpio: 46, status: 'OFF' }
      });

      // Visual: OFF
      btn.classList.remove('pulsing');
      btn.disabled = false;
    }, 1000);
  });
}
