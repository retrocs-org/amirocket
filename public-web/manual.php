<?php
declare(strict_types=1);
require_once __DIR__.'/includes/page.php';
require_once __DIR__.'/includes/amigaguide.php';
$nodes = ar_guide_nodes(file_get_contents(__DIR__.'/docs/AmiRocket.guide'));
$key = isset($_GET['node']) && is_string($_GET['node']) ? strtoupper(substr($_GET['node'], 0, 64)) : 'MAIN';
$query = isset($_GET['q']) && is_string($_GET['q']) ? trim(substr($_GET['q'], 0, 128)) : '';
$node = $nodes[$key] ?? null;
if (!$node && $query==='') http_response_code(404);
page_start('AmigaGuide manual');
?>
<p class="manual-notice">Browse the manual shipped with the current website source. It may describe development features; for an older release, use its bundled manual. <a href="docs/AmiRocket.guide" download>Download the original .guide</a>.</p>
<form class="manual-search" action="manual.php" method="get" role="search"><label for="manual-query">Search the manual</label><div><input id="manual-query" type="search" name="q" maxlength="128" value="<?= h($query) ?>" placeholder="Try themes, downloads or ARexx"><button type="submit" class="button primary">Search</button></div></form>
<div class="manual-layout"><aside><nav aria-label="Manual topics"><h2>Topics</h2><?php foreach ($nodes as $id=>$item): ?><a href="manual.php?node=<?= rawurlencode($id) ?>"<?= $query==='' && $key===$id ? ' aria-current="page"' : '' ?>><?= h($id==='MAIN'?'Contents':$item['title']) ?></a><?php endforeach; ?></nav></aside>
<article class="manual-topic">
<?php if ($query!==''): ?><h2>Search results</h2><p>Results for “<?= h($query) ?>”.</p><?php $found=0; foreach ($nodes as $id=>$item): $text=ar_guide_text($item['body']); $position=stripos($text,$query); if ($position===false && stripos($item['title'],$query)===false) continue; $found++; ?><section class="manual-result"><h3><a href="manual.php?node=<?= rawurlencode($id) ?>"><?= h($item['title']) ?></a></h3><p><?= h(($position>80?'…':'').trim(substr($text,max(0,(int)$position-80),240)).'…') ?></p></section><?php endforeach; if (!$found): ?><p>No topics match. Try a shorter word, or choose a topic from the index.</p><?php endif; ?>
<?php elseif (!$node): ?><h2>Topic not found</h2><p>Choose a topic from the index or <a href="manual.php">return to Contents</a>.</p>
<?php else: ?><h2><?= h($node['title']) ?></h2><div class="guide-text"><?= ar_guide_html($node['body'],$nodes) ?></div><?php $keys=array_keys($nodes); $position=array_search($key,$keys,true); ?><nav class="manual-paging" aria-label="Topic navigation"><?php if ($position>0): ?><a href="manual.php?node=<?= rawurlencode($keys[$position-1]) ?>">Previous topic</a><?php endif; ?><a href="manual.php">Contents</a><?php if ($position<count($keys)-1): ?><a href="manual.php?node=<?= rawurlencode($keys[$position+1]) ?>">Next topic</a><?php endif; ?></nav><?php endif; ?>
</article></div>
<?php page_end(); ?>
