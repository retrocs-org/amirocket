<?php
require_once __DIR__.'/includes/page.php';
require_once __DIR__.'/includes/releases.php';
$catalog=ar_release_catalog();
page_start('Releases and documentation');
echo '<p><a href="verify.php">How to verify a SHA-256 download checksum</a> · <a href="compatibility.php">Compatibility and test evidence</a></p>';
if ($catalog['stale']) echo '<p role="status">GitHub is temporarily unavailable. Saved release information remains available.</p>';
if ($catalog['checked_at']) echo '<p>Last checked '.h(gmdate('Y-m-d H:i',$catalog['checked_at'])).' UTC.</p>';
if (!$catalog['releases']) echo '<p>No published release information is available. <a href="'.AR_RELEASE_REPO.'/releases">Check GitHub releases</a>.</p>';
foreach ($catalog['releases'] as $release):
$tag=rawurlencode($release['tag']); ?>
<article class="release-entry"><h2>AmiRocket <?= h($release['version']) ?><?= $release['prerelease'] ? ' (preview)' : '' ?></h2>
<p><a href="<?= h($release['release_url']) ?>">Published release and assets</a> · <a href="<?= AR_RELEASE_REPO ?>/blob/<?= h($tag) ?>/docs/AmiRocket.guide">Manual for this release</a> · <a href="<?= AR_RELEASE_REPO ?>/blob/<?= h($tag) ?>/README.md">Usage for this release</a></p>
<?php if ($release['notes']): ?><div class="release-notes"><?= render_release_notes($release['notes']) ?></div><?php else: ?><p>Read the release notes on the published release page above.</p><?php endif; ?>
</article><?php endforeach; page_end();
