/* global Pebble, localStorage */

var KEY_DISPLAY_TEXT = 0;
var STORAGE_KEY = 'display_text';

var CONFIG_BASE_URL = 'https://takeakitotoda.github.io/pebble-font-check/config.html';

function buildConfigUrl(currentText) {
  return CONFIG_BASE_URL + '?text=' + encodeURIComponent(currentText || '');
}

function sendToWatch(displayText) {
  var msg = {};
  msg[KEY_DISPLAY_TEXT] = displayText;
  Pebble.sendAppMessage(msg,
    function() { console.log('[font-check] Text sent to watch'); },
    function(e) { console.log('[font-check] Send failed: ' + JSON.stringify(e)); }
  );
}

Pebble.addEventListener('ready', function() {
  console.log('[font-check] PebbleKit JS ready');
  var saved = localStorage.getItem(STORAGE_KEY);
  if (saved) {
    sendToWatch(saved);
  }
});

Pebble.addEventListener('showConfiguration', function() {
  var current = localStorage.getItem(STORAGE_KEY) || '';
  Pebble.openURL(buildConfigUrl(current));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e.response || e.response === '') {
    console.log('[font-check] Config cancelled');
    return;
  }
  try {
    var settings = JSON.parse(decodeURIComponent(e.response));
    if (typeof settings.display_text === 'string') {
      localStorage.setItem(STORAGE_KEY, settings.display_text);
      sendToWatch(settings.display_text);
    }
  } catch (err) {
    console.log('[font-check] Failed to parse config response: ' + err);
  }
});
