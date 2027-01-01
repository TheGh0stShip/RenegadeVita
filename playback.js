'use strict';

// Keep the sound from following the viewer to the next clip.
document.addEventListener('play', event => {
  if (!(event.target instanceof HTMLVideoElement) || !event.target.closest('#footage')) return;
  for (const video of document.querySelectorAll('#footage video')) {
    if (video !== event.target && !video.paused) video.pause();
  }
}, true);

// Keep the MP4 time links usable without scripting and in a new tab.
const player = document.querySelector('#pstv video');
for (const link of document.querySelectorAll('#pstv a[href*="#t="]')) {
  link.addEventListener('click', event => {
    if (!player || event.button !== 0 || event.ctrlKey || event.metaKey ||
        event.altKey || event.shiftKey || !player.canPlayType('video/mp4')) return;
    const start = Number(link.hash.slice(3));
    if (!Number.isFinite(start) || start < 0) return;
    player.currentTime = start;
    event.preventDefault();
    player.focus({preventScroll: true});
    player.play().catch(error => {
      if (error.name !== 'AbortError' && player.error) location.assign(link.href);
    });
  });
}
