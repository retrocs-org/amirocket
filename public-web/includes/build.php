<?php
declare(strict_types=1);
function site_build(): array {
    static $build;
    if ($build === null) {
        $raw = @file_get_contents(__DIR__.'/../site.json');
        $data = $raw === false ? null : json_decode($raw, true);
        $build = is_array($data) && preg_match('/^[a-f0-9]{64}$/D', $data['revision'] ?? '') ? $data : [];
    }
    return $build;
}
function site_asset(string $path): string {
    $digest=site_build()['files'][$path]??'';
    return $path.(is_string($digest) && preg_match('/^[a-f0-9]{64}$/D',$digest)?'?v='.substr($digest,0,12):'');
}
function site_revision_label(): string { return substr(site_build()['revision'] ?? 'unprepared', 0, 12); }
function site_build_headers(): void {
    header('X-AmiRocket-Site-Revision: '.(site_build()['revision'] ?? 'unprepared'));
}
function site_build_footer(): void {
    echo '<a class="site-revision" href="site-info.php">Website revision '.htmlspecialchars(site_revision_label(), ENT_QUOTES, 'UTF-8').'</a>';
}
function site_integrity(): array {
    $build = site_build(); $changed = [];
    if (!$build || !is_array($build['files'] ?? null)) return ['status'=>'unprepared','changed'=>[]];
    foreach ($build['files'] as $name=>$digest) {
        if (!is_string($name) || !preg_match('~^[a-zA-Z0-9_./-]+$~D',$name) || str_contains($name,'..') || str_starts_with($name,'/') || !is_string($digest)) { $changed[]='Invalid manifest entry'; continue; }
        $path = __DIR__.'/../'.$name;
        if (!is_file($path) || @hash_file('sha256',$path) !== $digest) $changed[]=$name;
    }
    $expected = hash('sha256', json_encode($build['files'], JSON_UNESCAPED_SLASHES));
    if ($expected !== ($build['revision'] ?? '')) $changed[]='Manifest revision';
    return ['status'=>$changed?'mismatch':'complete','changed'=>$changed];
}
