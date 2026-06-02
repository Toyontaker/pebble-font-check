/* global Pebble, localStorage */

var KEY_DISPLAY_TEXT = 0;
var STORAGE_KEY = 'display_text';

// Config page HTML — embedded as a data URI so no hosting is required.
// INITIAL_TEXT placeholder is replaced with the actual saved value before opening.
var CONFIG_HTML = [
  '<!DOCTYPE html>',
  '<html>',
  '<head>',
  '<meta name="viewport" content="width=device-width,initial-scale=1">',
  '<meta charset="UTF-8">',
  '<title>Font Check</title>',
  '<style>',
  '*{box-sizing:border-box;margin:0;padding:0}',
  'body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;',
  '     background:#f2f2f7;padding:0}',
  '.container{max-width:500px;margin:0 auto;padding:24px 16px}',
  'h1{font-size:20px;font-weight:600;color:#1c1c1e;margin-bottom:6px}',
  '.subtitle{font-size:13px;color:#8e8e93;margin-bottom:24px}',
  '.card{background:#fff;border-radius:12px;padding:16px;',
  '      box-shadow:0 1px 3px rgba(0,0,0,0.1)}',
  'label{display:block;font-size:13px;font-weight:600;color:#6c6c70;',
  '       text-transform:uppercase;letter-spacing:0.4px;margin-bottom:8px}',
  'textarea{width:100%;padding:10px 12px;font-size:16px;',
  '          border:1px solid #d1d1d6;border-radius:8px;',
  '          height:160px;resize:vertical;font-family:inherit;',
  '          outline:none;transition:border-color .2s}',
  'textarea:focus{border-color:#007aff}',
  '.hint{font-size:12px;color:#8e8e93;margin-top:8px}',
  '.buttons{display:flex;gap:12px;margin-top:24px}',
  'button{flex:1;padding:13px;font-size:16px;font-weight:600;',
  '        border:none;border-radius:10px;cursor:pointer;',
  '        transition:opacity .1s;-webkit-tap-highlight-color:transparent}',
  'button:active{opacity:0.7}',
  '.btn-save{background:#007aff;color:#fff}',
  '.btn-cancel{background:#e5e5ea;color:#1c1c1e}',
  '</style>',
  '</head>',
  '<body>',
  '<div class="container">',
  '  <h1>Font Check</h1>',
  '  <p class="subtitle">ウォッチに表示するテキストを設定します</p>',
  '  <div class="card">',
  '    <label for="txt">表示テキスト</label>',
  '    <textarea id="txt" placeholder="表示するテキストを入力してください..."></textarea>',
  '    <p class="hint">このテキストがウォッチに表示されます。数字フォント（LECO / Bitham数字）の確認には数字を含めることをおすすめします。</p>',
  '  </div>',
  '  <div class="buttons">',
  '    <button class="btn-cancel" onclick="doCancel()">キャンセル</button>',
  '    <button class="btn-save" onclick="doSave()">保存</button>',
  '  </div>',
  '</div>',
  '<script>',
  '(function() {',
  '  var INITIAL_TEXT = \'\'; /* PLACEHOLDER */',
  '  document.getElementById(\'txt\').value = INITIAL_TEXT;',
  '  window.doSave = function() {',
  '    var v = document.getElementById(\'txt\').value;',
  '    var payload = encodeURIComponent(JSON.stringify({ display_text: v }));',
  '    document.location = \'pebblejs://close#\' + payload;',
  '  };',
  '  window.doCancel = function() {',
  '    document.location = \'pebblejs://close\';',
  '  };',
  '})();',
  '<\/script>',
  '</body>',
  '</html>'
].join('\n');

// Replace the INITIAL_TEXT placeholder with the actual persisted value.
function buildConfigUrl(currentText) {
  var safeText = (currentText || '').replace(/\\/g, '\\\\').replace(/'/g, "\\'");
  var html = CONFIG_HTML.replace(
    "var INITIAL_TEXT = ''; /* PLACEHOLDER */",
    "var INITIAL_TEXT = " + JSON.stringify(currentText || '') + ";"
  );
  return 'data:text/html,' + encodeURIComponent(html);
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
