<?php
require_once __DIR__.'/includes/page.php';
header('Cache-Control: no-store, max-age=0');
$build=site_build();$integrity=site_integrity();
if (($_GET['format'] ?? '') === 'json') {
    header('Content-Type: application/json; charset=utf-8');
    site_build_headers();
    echo json_encode(['revision'=>$build['revision']??null,'prepared_at'=>$build['prepared_at']??null,'integrity'=>$integrity], JSON_PRETTY_PRINT|JSON_UNESCAPED_SLASHES);exit;
}
page_start('Website revision'); ?>
<p>This identifies the website files served here. It is independent of the application release and the last GitHub catalogue refresh.</p>
<dl class="site-details"><dt>Content revision</dt><dd><code><?= h($build['revision']??'Not prepared') ?></code></dd><dt>Prepared at (UTC)</dt><dd><?= h($build['prepared_at']??'Unknown') ?></dd><dt>Deployed files</dt><dd><?= $integrity['status']==='complete'?'All manifest files match':($integrity['status']==='mismatch'?'Files differ or are missing — deployment may be incomplete':'No build manifest available') ?></dd></dl>
<?php if($integrity['changed']): ?><p>Changed or missing public files:</p><ul><?php foreach($integrity['changed'] as $name): ?><li><code><?= h($name) ?></code></li><?php endforeach; ?></ul><?php endif; ?>
<p><a href="site-info.php?format=json">Machine-readable revision and integrity status</a></p>
<h2>Check a deployment</h2><p>Compare this full revision with <code>site.json</code> in the prepared website directory. Upload the complete directory together. A matching revision and “All manifest files match” confirm that these files match that prepared build; they do not establish that it is the newest build you intended to deploy.</p>
<p>If this page looks old, request it with a fresh query parameter and bypass any proxy cache. Its response asks caches not to store it. The preparation time is not the deployment time.</p>
<pre><code>curl -fsS 'https://amirocket.retrocs.org/site-info.php?format=json&amp;check=YOUR-REVISION'</code></pre>
<?php page_end(); ?>
