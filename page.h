#pragma once
#include <Arduino.h>

// The setup page. It must work without internet, so nothing is loaded from elsewhere.
static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>3615 setup</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#111;color:#ddd;font:17px/1.45 ui-monospace,Menlo,Consolas,monospace}
main{max-width:30rem;margin:auto;padding:1rem}
h1{background:#eee;color:#111;font-size:1.1rem;padding:.4rem .7rem;margin:0 0 1rem}
h2{font-size:1rem;margin:1.6rem 0 .2rem;color:#fff}
label{display:block;margin:.8rem 0 .2rem}
input,select,button{width:100%;font:inherit;padding:.6rem;border-radius:0;border:1px solid #777;background:#000;color:#fff}
input:focus,select:focus,button:focus{outline:3px solid #fff}
button{background:#eee;color:#111;border:0;margin-top:1.4rem;font-weight:bold}
button.small{background:#333;color:#fff;margin-top:.5rem;font-weight:normal}
button:disabled{opacity:.5}
.check{display:flex;gap:.6rem;align-items:center}.check input{width:auto}
small{color:#aaa;display:block;margin-top:.2rem}
#message{white-space:pre-wrap;min-height:3rem;margin-top:1rem;color:#fff}
[hidden]{display:none!important}
</style></head><body><main>
<h1>3615 MINITEL SETUP</h1>
<form id="form">
<h2>1. Your WiFi</h2>
<label for="list">Network</label>
<select id="list"><option value="">Searching...</option></select>
<button type="button" class="small" id="again">Search again</button>
<div id="otherBox" hidden><label for="other">Network name</label><input id="other" maxlength="32" autocapitalize="none" autocorrect="off"></div>
<label for="password">WiFi password</label>
<input id="password" type="password" maxlength="64" autocomplete="off">
<small id="passwordHint">2.4 GHz networks only. Leave empty for an open network.</small>
<h2>2. The AI service</h2>
<label for="service">Service</label>
<select id="service">
<option value="https://api.mistral.ai/v1" data-model="mistral-small-2603" data-painter="mistral-5-flash">Mistral</option>
<option value="https://api.openai.com/v1">OpenAI</option>
<option value="https://openrouter.ai/api/v1">OpenRouter</option>
<option value="https://api.groq.com/openai/v1">Groq</option>
<option value="">Other (OpenAI-compatible)</option>
</select>
<div id="urlBox" hidden><label for="url">Address</label><input id="url" maxlength="200" placeholder="https://example.com/v1" autocapitalize="none" autocorrect="off">
<small id="plain" hidden>http:// is not encrypted. Use it only for a computer in your own network.</small></div>
<label for="model">Model</label>
<input id="model" maxlength="100" placeholder="name from the service's model list" autocapitalize="none" autocorrect="off">
<label for="painter">Model for drawings</label>
<input id="painter" maxlength="100" placeholder="empty: same model" autocapitalize="none" autocorrect="off">
<label for="key">API key</label>
<input id="key" type="password" maxlength="300" autocomplete="off">
<small id="keyHint">Stored only in the Minitel box and sent only to this service.</small>
<h2>3. The theme</h2>
<label for="theme">Look and personality</label>
<select id="theme"></select>
<small>You can also change it on the Minitel: type *theme</small>
<label class="check"><input type="checkbox" id="skip"> Save without testing</label>
<button id="save">Test and save</button>
</form>
<div id="message" role="status" aria-live="polite"></div>
<small>Unofficial open-source project, no connection with Mistral AI or Orange.<br>github.com/der-informatik0r/minitel_3615</small>
</main><script>
const $ = id => document.getElementById(id);
let saved = {}, busy = false;
const chosenUrl = () => $('service').value || $('url').value.trim();
const chosenWifi = () => $('list').value === '?' ? $('other').value : $('list').value;

function hints() {
  $('otherBox').hidden = $('list').value !== '?';
  $('urlBox').hidden = $('service').value !== '';
  $('plain').hidden = !$('url').value.trim().startsWith('http://');
  $('password').placeholder = saved.hasPassword && chosenWifi() === saved.wifi ? 'saved, leave empty to keep' : '';
  $('key').placeholder = saved.hasKey && chosenUrl() === saved.url ? 'saved, leave empty to keep' : '';
}
async function json(path, options) {
  const answer = await fetch(path, {cache: 'no-store', ...options});
  if (!answer.ok) throw new Error(answer.status);
  return answer.json();
}
async function networks(again) {
  $('again').disabled = true;
  if (again) await json('/networks?again=1').catch(() => {});
  for (let i = 0; i < 12; i++) {
    const found = await json('/networks').catch(() => null);
    if (found && !found.scanning) {
      const names = [...new Set(found.networks)], before = chosenWifi() || saved.wifi;
      if (before && !names.includes(before)) names.unshift(before);
      $('list').replaceChildren(...names.map(n => new Option(n, n)), new Option('Other network...', '?'));
      if (before) $('list').value = before;
      break;
    }
    await new Promise(r => setTimeout(r, 1000));
  }
  if ($('list').options.length === 1 && !$('list').value)
    $('list').replaceChildren(new Option('Other network...', '?'));
  $('again').disabled = false;
  hints();
}
async function watch() {
  let lost = 0;
  while (busy) {
    await new Promise(r => setTimeout(r, 1000));
    try {
      const state = await json('/state');
      lost = 0;
      $('message').textContent = state.message;
      if (state.done) { $('form').hidden = true; return; }
      if (state.message !== 'Checking...' && !state.message.startsWith('Testing')) break;
    } catch (e) {
      if (++lost > 4) $('message').textContent = 'No contact. The Minitel screen shows what happens next.\nIf it asks you to try again, rejoin 3615-SETUP.';
    }
  }
  busy = false;
  $('save').disabled = false;
}
$('form').onsubmit = async event => {
  event.preventDefault();
  if (busy) return;
  busy = true;
  $('save').disabled = true;
  $('message').textContent = 'Sending...';
  try {
    const body = new URLSearchParams({wifi: chosenWifi(), password: $('password').value, url: chosenUrl(),
      model: $('model').value, painter: $('painter').value, key: $('key').value, theme: $('theme').value, skip: $('skip').checked ? '1' : '0'});
    const answer = await json('/save', {method: 'POST', body});
    if (!answer.error) { $('message').textContent = 'Checking...'; watch(); return; }
    $('message').textContent = answer.error;
  } catch (e) {
    $('message').textContent = 'No contact with the Minitel. Are you still on 3615-SETUP?';
  }
  busy = false;
  $('save').disabled = false;
};
$('service').onchange = () => { $('model').value = $('service').selectedOptions[0].dataset.model || ''; $('painter').value = $('service').selectedOptions[0].dataset.painter || ''; hints(); };
$('list').onchange = $('other').oninput = $('url').oninput = hints;
$('again').onclick = () => networks(true);
(async () => {
  saved = await json('/state').catch(() => ({}));
  if (saved.url) {
    $('service').value = [...$('service').options].some(o => o.value === saved.url) ? saved.url : '';
    if (!$('service').value) $('url').value = saved.url;
    $('model').value = saved.model;
    $('painter').value = saved.painter;
  }
  $('theme').replaceChildren(...(saved.themes || []).map(t => new Option(t.title, t.id)));
  $('theme').value = saved.theme;
  hints();
  networks(false);
})();
</script></body></html>
)HTML";
