<?php
declare(strict_types=1);
require_once __DIR__.'/build.php';
function h(string $s): string { return htmlspecialchars($s, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'); }
require_once __DIR__.'/layout.php';
function page_start(string $title): void { site_build_headers(); ?>
<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title><?= h($title) ?> — AmiRocket</title><link rel="stylesheet" href="styles.css?v=<?= substr(hash_file('sha256',__DIR__.'/../styles.css'),0,12) ?>"><meta name="theme-color" content="#fafbfc"><link rel="icon" href="assets/amirocket.png"></head><body><a class="skip" href="#main">Skip to content</a><?php ar_site_header(); ?><main id="main" class="wrap document"><div class="document-label">AMIROCKET / DOCUMENTATION</div><h1><?= h($title) ?></h1>
<?php }
function page_end(): void { ?></main><?php ar_site_footer(); ?></body></html><?php }
function render_release_notes(string $notes): string {
    $html=''; $list=false;
    foreach (preg_split('/\r?\n/', $notes) as $line) {
        if (str_starts_with($line,'- ')) {
            if (!$list) { $html.='<ul>'; $list=true; }
            $html.='<li>'.h(substr($line,2)).'</li>'; continue;
        }
        if ($list) { $html.='</ul>'; $list=false; }
        if (preg_match('/^#{1,6} (.+)$/',$line,$m)) $html.='<h3>'.h($m[1]).'</h3>';
        elseif (trim($line)!=='') $html.='<p>'.h($line).'</p>';
    }
    return $html.($list?'</ul>':'');
}
