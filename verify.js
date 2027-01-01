'use strict';
const picker = document.querySelector('#package');
const result = document.querySelector('#result');
const packages = Array.from(document.querySelectorAll('code[data-build][data-size]'), node => ({
  expected: node.textContent.trim(),
  size: Number(node.dataset.size),
  build: node.dataset.build
}));
let job = 0;

if (window.crypto?.subtle && window.File && File.prototype.arrayBuffer) {
  document.querySelector('#checker').hidden = false;
  picker.addEventListener('change', async () => {
    const id = ++job;
    const file = picker.files[0];
    result.className = '';
    result.textContent = '';
    if (!file) return;
    const candidates = packages.filter(entry => entry.size === file.size);
    if (!candidates.length) {
      result.textContent = 'Size mismatch. Choose an original dev541, dev433 or dev419 VPK from GitHub.';
      return;
    }
    result.textContent = 'Checking file…';
    try {
      const digest = await crypto.subtle.digest('SHA-256', await file.arrayBuffer());
      if (id !== job) return;
      const hash = Array.from(new Uint8Array(digest), n => n.toString(16).padStart(2, '0')).join('');
      const match = candidates.find(entry => entry.expected === hash);
      if (match) {
        result.className = 'pass';
        result.textContent = `Verified. The SHA-256 matches ${match.build}.`;
      } else {
        result.textContent = 'Checksum mismatch. Do not install this file. Download the VPK again from GitHub.';
      }
    } catch {
      if (id === job) result.textContent = 'Could not read the file. Use the checksum below to verify manually.';
    }
  });
}
