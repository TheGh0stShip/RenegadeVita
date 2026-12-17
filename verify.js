'use strict';
const picker = document.querySelector('#package');
const result = document.querySelector('#result');
const expected = document.querySelector('#digest').textContent.trim();
let job = 0;

if (window.crypto?.subtle && window.File && File.prototype.arrayBuffer) {
  document.querySelector('#checker').hidden = false;
  picker.addEventListener('change', async () => {
    const id = ++job;
    const file = picker.files[0];
    result.className = '';
    result.textContent = '';
    if (!file) return;
    if (file.size !== 6011537) {
      result.textContent = 'Size mismatch. Select the original dev265 VPK (6,011,537 bytes).';
      return;
    }
    result.textContent = 'Checking file…';
    try {
      const digest = await crypto.subtle.digest('SHA-256', await file.arrayBuffer());
      if (id !== job) return;
      const hash = Array.from(new Uint8Array(digest), n => n.toString(16).padStart(2, '0')).join('');
      if (hash === expected) {
        result.className = 'pass';
        result.textContent = 'Verified. The SHA-256 matches dev265.';
      } else {
        result.textContent = 'Checksum mismatch. Do not install this file as dev265. Download it again from GitHub.';
      }
    } catch {
      if (id === job) result.textContent = 'Could not read the file. Use the checksum below to verify manually.';
    }
  });
}
