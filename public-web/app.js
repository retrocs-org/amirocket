const screenshot = document.getElementById('chat-screenshot');
const fullSize = document.getElementById('chat-screenshot-link');
const themeNames = { mocha: 'Catppuccin Mocha', nord: 'Nord', classic: 'Classic Blue' };
for (const button of document.querySelectorAll('[data-screenshot]')) {
  button.addEventListener('click', () => {
    if (!screenshot || !fullSize) return;
    screenshot.src = button.dataset.screenshotSrc;
    fullSize.href = screenshot.src;
    screenshot.alt = `AmiRocket running on AmigaOS 3.2 in the ${themeNames[button.dataset.screenshot] || 'selected'} theme`;
    for (const choice of document.querySelectorAll('[data-screenshot]')) choice.setAttribute('aria-pressed', String(choice === button));
  });
}

// Native links and all gallery sections remain available without JavaScript.
const galleryTabs = document.querySelector('.gallery-tabs');
const panels = Array.from(document.querySelectorAll('.gallery-panel'));
if (galleryTabs && panels.length) {
  const choices = [{ label: 'Highlights', panels: panels.slice(0, 1) }, ...panels.slice(1).map(panel => ({ label: panel.dataset.galleryLabel, panels: [panel] })), { label: 'All screenshots', panels }];
  const buttons = choices.map((choice, index) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = choice.label;
    button.setAttribute('aria-pressed', String(index === 0));
    button.addEventListener('click', () => {
      for (const panel of panels) panel.hidden = !choice.panels.includes(panel);
      for (const item of buttons) item.setAttribute('aria-pressed', String(item === button));
    });
    galleryTabs.append(button);
    return button;
  });
  for (const panel of panels) panel.hidden = panel !== panels[0];
  galleryTabs.hidden = false;
}

if (typeof HTMLDialogElement !== 'undefined' && typeof HTMLDialogElement.prototype.showModal === 'function') {
  const dialog = document.createElement('dialog');
  dialog.className = 'image-lightbox';
  dialog.setAttribute('aria-label', 'Screenshot viewer');
  dialog.innerHTML = '<div class="lightbox-heading"><p>Inside AmiRocket</p><button class="lightbox-close" type="button" autofocus>Close</button></div><div class="lightbox-media"><img alt=""></div><p class="lightbox-caption"></p>';
  document.body.append(dialog);
  const image = dialog.querySelector('img');
  const caption = dialog.querySelector('.lightbox-caption');
  dialog.querySelector('button').addEventListener('click', () => dialog.close());
  dialog.addEventListener('click', event => { if (event.target === dialog) { const rect = dialog.getBoundingClientRect(); if (event.clientX < rect.left || event.clientX > rect.right || event.clientY < rect.top || event.clientY > rect.bottom) dialog.close(); } });
  for (const link of document.querySelectorAll('.native-gallery figure > a, #chat-screenshot-link, .screenshot-link')) {
    link.addEventListener('click', event => {
      if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey || event.button !== 0) return;
      const thumbnail = link.querySelector('img');
      if (!thumbnail) return;
      event.preventDefault();
      image.src = link.href;
      image.alt = thumbnail.alt;
      caption.textContent = link.closest('figure')?.querySelector('figcaption strong')?.textContent || thumbnail.alt;
      dialog.showModal();
      dialog.querySelector('.lightbox-media').scrollTo(0, 0);
    });
  }
}
