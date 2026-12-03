<?php
declare(strict_types=1);
require_once __DIR__.'/includes/releases.php';
require_once __DIR__.'/includes/build.php';
require_once __DIR__.'/includes/layout.php';
site_build_headers();
function site_escape(string $value): string { return htmlspecialchars($value, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'); }
$catalog=ar_release_catalog();
$latest=$catalog['releases'][0]??null;
$versionHtml=$latest?site_escape($latest['version']):'';
?>
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="description" content="Modern conversations. Amiga soul. AmiRocket is a native Rocket.Chat client for AmigaOS 3.2, with channels, messages, image previews, themes and plugins.">
<meta name="theme-color" content="#fafbfc"><title>AmiRocket — Modern conversations. Amiga soul.</title>
<link rel="icon" href="assets/amirocket.png"><link rel="stylesheet" href="styles.css?v=<?= substr(hash_file('sha256',__DIR__.'/styles.css'),0,12) ?>"><script src="app.js?v=<?= substr(hash_file('sha256',__DIR__.'/app.js'),0,12) ?>" defer></script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<?php ar_site_header(true); ?>
<main id="main">
<section class="hero wrap" aria-labelledby="hero-title">
<p class="eyebrow">NATIVE ROCKET.CHAT FOR AMIGAOS</p>
<h1 id="hero-title">Modern conversations.<br><span>Amiga soul.</span></h1>
<p class="hero-description">Your communities, back on Workbench.<br> A real Amiga application for staying in touch.</p>
<div class="hero-actions"><a class="button primary" href="#download">Get AmiRocket</a><a class="button secondary" href="#screenshots">See it in action</a></div>
<p class="release-note"><?php if ($latest): ?>Version <?= $versionHtml ?> <span aria-hidden="true">·</span> <?= $latest['prerelease']?'Preview release':'Published release' ?><?php else: ?>In development <span aria-hidden="true">·</span> First release coming soon<?php endif; ?></p>
<div class="product-stage">
<div class="stage-caption"><span>The desktop you know. The people you want to reach.</span><span>AmigaOS 3.2.3</span></div>
<a id="chat-screenshot-link" class="stage-image" href="<?= site_asset('assets/screenshots/chat-mocha.png') ?>" target="_blank" rel="noopener"><img id="chat-screenshot" src="<?= site_asset('assets/screenshots/chat-mocha.png') ?>" width="980" height="600" alt="Native AmiRocket client in the Catppuccin Mocha theme, showing conversations and the Workbench interface" fetchpriority="high"></a>
<div class="stage-controls"><span>Find your familiar.</span><div class="screenshot-themes" role="group" aria-label="Screenshot theme"><button type="button" data-screenshot="mocha" data-screenshot-src="<?= site_asset('assets/screenshots/chat-mocha.png') ?>" aria-pressed="true">Mocha</button><button type="button" data-screenshot="nord" data-screenshot-src="<?= site_asset('assets/screenshots/chat-nord.png') ?>" aria-pressed="false">Nord</button><button type="button" data-screenshot="classic" data-screenshot-src="<?= site_asset('assets/screenshots/theme-classic-blue.png') ?>" aria-pressed="false">Classic Blue</button></div><span class="stage-hint">Select the image for a closer look</span></div>
</div>
<dl class="platform-strip"><div><dt>Made for</dt><dd>AmigaOS 3.2</dd></div><div><dt>Runs on</dt><dd>68020 and newer</dd></div><div><dt>Feels at home</dt><dd>Native ReAction</dd></div><div><dt>Open by design</dt><dd>GPL-3.0-or-later</dd></div></dl>
</section>
<section class="product-section wrap" id="features" aria-labelledby="product-title">
<div class="section-heading"><p class="eyebrow">FAMILIAR BY NATURE</p><h2 id="product-title">Less between you<br>and the conversation.</h2><p>Channels, private messages and shared files.<br> All in a client that belongs on your Workbench.</p></div>
<article class="product-story"><div class="story-copy"><span class="story-label">YOUR WORKSPACE</span><h3>All your people.<br>One place.</h3><p>Keep multiple servers, favourite channels and direct messages together. Find a conversation, see who’s around and open a profile without losing your place.</p><a class="text-link" href="manual.php?node=USE">Explore everyday use</a></div><a class="story-image screenshot-link" href="<?= site_asset('assets/screenshots/members-sidebar.png') ?>" target="_blank" rel="noopener"><img src="<?= site_asset('assets/screenshots/members-sidebar.png') ?>" width="980" height="600" alt="AmiRocket conversation with the online members panel open" loading="lazy"></a></article>
<article class="product-story reverse"><div class="story-copy"><span class="story-label">BEYOND PLAIN TEXT</span><h3>A little more<br>to share.</h3><p>Preview a photo, open it in the image viewer or save the original. Follow a thread, share code and find the message you remember with conversation search.</p><a class="text-link" href="manual.php?node=CONTROLS">See the controls</a></div><a class="story-image screenshot-link" href="<?= site_asset('assets/screenshots/attachments.png') ?>" target="_blank" rel="noopener"><img src="<?= site_asset('assets/screenshots/attachments.png') ?>" width="980" height="600" alt="A native image preview and outlined downloadable attachment in AmiRocket" loading="lazy"></a></article>
<article class="product-story"><div class="story-copy"><span class="story-label">YOUR AMIGA, YOUR WAY</span><h3>Make yourself<br>at home.</h3><p>Start with a built-in palette or create your own. Adjust text and icons, import a theme, add plugins and decide when local notifications should interrupt you.</p><a class="text-link" href="manual.php?node=EXTENSIONS">Themes and extensions</a></div><a class="story-image screenshot-link" href="<?= site_asset('assets/screenshots/theme-editor.png') ?>" target="_blank" rel="noopener"><img src="<?= site_asset('assets/screenshots/theme-editor.png') ?>" width="980" height="600" alt="AmiRocket Preferences with its integrated theme editor" loading="lazy"></a></article>
</section>
<?php require __DIR__.'/includes/screenshots.php'; ?>
<section class="download-section" id="download" aria-labelledby="download-title"><div class="wrap download-layout"><div class="download-copy"><p class="eyebrow">YOUR NEXT CONVERSATION</p><h2 id="download-title">Back to<br>Workbench.</h2><p>Everything you need to get started: the client, Preferences, bundled plugins, installer, manual and corresponding source.</p><p class="download-version"><?= $latest?'Version '.$versionHtml:'First release coming soon' ?><?php if($latest && $latest['prerelease']): ?> <span>Preview release</span><?php endif; ?></p>
<?php if($latest && $latest['binary_url']): ?><a class="button primary" href="<?= site_escape($latest['binary_url']) ?>">Download for AmigaOS <span>.lha</span></a><p class="download-meta"><?= site_escape(ar_release_asset_meta($latest,'binary')) ?></p><div class="download-links"><?php if($latest['checksums_url']): ?><a href="<?= site_escape($latest['checksums_url']) ?>">SHA-256 checksum</a><?php endif; ?><a href="verify.php">Verify your download</a><a href="<?= site_escape($latest['release_url']) ?>">Release notes</a></div><?php else: ?><span class="button unavailable" aria-disabled="true">Download coming soon</span><p><a class="text-link" href="<?= AR_RELEASE_REPO ?>/releases">Follow releases on GitHub</a></p><?php endif; ?>
<?php if($catalog['stale']): ?><p class="release-refresh-note">GitHub is temporarily unavailable; showing saved release information where available.</p><?php endif; ?><?php if($catalog['checked_at']): ?><p class="release-refresh-note">Release information last checked <?= site_escape(gmdate('Y-m-d H:i',$catalog['checked_at'])) ?> UTC.</p><?php endif; ?>
</div><div class="requirements"><h3>A place on your desk.</h3><dl><div><dt>System</dt><dd>AmigaOS 3.2 with ReAction</dd></div><div><dt>Processor</dt><dd>Motorola 68020 or newer</dd></div><div><dt>Network</dt><dd>A bsdsocket.library TCP/IP stack</dd></div><div><dt>HTTPS</dt><dd>AmiSSL 5.1 or newer</dd></div><div><dt>Images</dt><dd>Suitable picture datatypes</dd></div></dl><p>Extract the full archive and open <strong>Install</strong>. Add your workspace in AmiRocketPrefs, then connect.</p><a class="text-link" href="manual.php?node=INSTALL">Read the installation guide</a></div>
<div class="download-resources"><?php foreach(['sdk_url'=>['Plugin SDK','sdk'],'source_url'=>['Release source','source']] as $key=>$label): ?><?php if($latest && $latest[$key]): ?><a href="<?= site_escape($latest[$key]) ?>"><strong><?= $label[0] ?></strong><span><?= site_escape(ar_release_asset_meta($latest,$label[1])) ?></span></a><?php else: ?><div><strong><?= $label[0] ?></strong><span>Available with a published release</span></div><?php endif; ?><?php endforeach; ?><a href="manual.php"><strong>AmigaGuide online</strong><span>Browse the complete manual</span></a></div>
</div></section>
<section class="source-section wrap" id="source"><div><p class="eyebrow">YOURS TO EXPLORE</p><h2>Open source.<br>Open possibilities.</h2><p>The client, Preferences, plugins and manual are on GitHub. Build from source, create an extension or help shape what comes next.</p><div class="hero-actions"><a class="button primary" href="https://github.com/retrocs-org/amirocket">View on GitHub</a><a class="text-link" href="source.php">Build it yourself</a></div></div><div class="source-preview"><div class="terminal-heading"><span>Get the source</span><span>Git / HTTPS</span></div><pre><code>git clone https://github.com/retrocs-org/amirocket.git
cd amirocket
make amiga \
  AMIGA_PREFIX=/path/to/toolchain \
  BUILDS_DIR="$PWD/work/native/AmiRocket"</code></pre><p>A cross-compiler and Amiga SDK are required.<br><a href="source.php">Read the build guide for the full setup.</a></p></div></section>
<section class="platform-section wrap" id="about-rocketchat"><div><p class="eyebrow">THE PLATFORM BEHIND IT</p><h2>Your community.<br>Your infrastructure.</h2></div><div><p>Rocket.Chat brings channels, direct messages and file sharing into a workspace your team or community can host. AmiRocket connects your Amiga to that world.</p><p>AmiRocket is an independent client, not an official Rocket.Chat application.</p><a class="text-link" href="https://www.rocket.chat/" target="_blank" rel="noopener noreferrer">About Rocket.Chat</a></div></section>
<section class="help-section wrap"><h2>A little guidance?</h2><p>Setup questions, compatible systems and everyday shortcuts.</p><div><a href="manual.php">Read the manual</a><a href="help.php">Get help</a><a href="compatibility.php">Check compatibility</a></div></section>
</main>
<?php ar_site_footer(); ?>
</body></html>
