<?php
declare(strict_types=1);
require_once __DIR__.'/../includes/amigaguide.php';
$count = 0;
function check(bool $value): void { global $count; $count++; if (!$value) throw new RuntimeException('Guide check '.$count.' failed'); }
$source = file_get_contents(__DIR__.'/../../docs/AmiRocket.guide');
$nodes = ar_guide_nodes($source);
check(count($nodes) === 10 && isset($nodes['MAIN'], $nodes['INSTALL'], $nodes['EXTENSIONS']));
foreach ($nodes as $key=>$node) {
    check($node['title'] !== '' && $node['body'] !== '');
    $html = ar_guide_html($node['body'], $nodes);
    check(!str_contains($html, '@{'));
    preg_match_all('/href="manual.php\?node=([A-Z0-9_-]+)"/', $html, $links);
    foreach ($links[1] as $target) check(isset($nodes[$target]));
    check(!str_contains($html,'@ENDNODE') && !str_contains($html,'@DATABASE'));
}
check(str_contains(ar_guide_html($nodes['MAIN']['body'],$nodes), '<strong>AmiRocket'));
check(str_contains(ar_guide_html($nodes['MAIN']['body'],$nodes), 'manual.php?node=INSTALL'));
check(str_contains(ar_guide_text($nodes['MAIN']['body']), 'Installation and upgrades'));
check(!str_contains(ar_guide_text($nodes['MAIN']['body']), ' LINK '));
check(ar_guide_html('<script>alert(1)</script>',[]) === '&lt;script&gt;alert(1)&lt;/script&gt;');
check(ar_guide_html('@{"Run <bad>" SYSTEM "Delete SYS: ALL"}',[]) === 'Run &lt;bad&gt;');
check(ar_guide_html('@{"Unsafe" LINK javascript:alert(1)}',[]) === 'Unsafe');
check(ar_guide_html('@{"Missing" LINK MISSING}',[]) === 'Missing');
check(ar_guide_html('@{b}bold',[]) === '<strong>bold</strong>');
check(ar_guide_html('@{ub}literal',[]) === 'literal');
check(ar_guide_html('@{b}bold @{i}both@{ub}',[]) === '<strong>bold <em>both</em></strong>');
try { ar_guide_nodes("@NODE MAIN \"One\"\n@ENDNODE\n@NODE main \"Two\""); check(false); } catch (RuntimeException $error) { check($error->getMessage()==='Duplicate manual topic'); }
echo $count." AmigaGuide parser checks passed.\n";
