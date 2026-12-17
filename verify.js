'use strict';
const picker = document.querySelector('#package');
const result = document.querySelector('#result');
const digestNode = document.querySelector('#digest');
const expected = digestNode.textContent.trim();
const size = Number(digestNode.dataset.size);
const build = digestNode.dataset.build;
let job = 0;

if (window.crypto?.subtle && window.File && File.prototype.arrayBuffer) {
  document.querySelector('#checker').hidden = false;
  picker.addEventListener('change', async () => {
    const id = ++job;
    const file = picker.files[0];
    result.className = '';
    result.textContent = '';
    if (!file) return;
    if (file.size !== size) {
      result.textContent = `Size mismatch. Select the original ${build} VPK (${size.toLocaleString('en-US')} bytes).`;
      return;
    }
    result.textContent = 'Checking file…';
    try {
      const digest = await crypto.subtle.digest('SHA-256', await file.arrayBuffer());
      if (id !== job) return;
      const hash = Array.from(new Uint8Array(digest), n => n.toString(16).padStart(2, '0')).join('');
      if (hash === expected) {
        result.className = 'pass';
        result.textContent = `Verified. The SHA-256 matches ${build}.`;
      } else {
        result.textContent = `Checksum mismatch. Do not install this file as ${build}. Download it again from GitHub.`;
      }
    } catch {
      if (id === job) result.textContent = 'Could not read the file. Use the checksum below to verify manually.';
    }
  });
}
