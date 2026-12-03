<?php
declare(strict_types=1);

/** Read the shipped manual only. No user-supplied files or executable actions. */
function ar_guide_nodes(string $source): array {
    $nodes = []; $key = null;
    foreach (preg_split('/\r?\n/', $source) as $line) {
        if (preg_match('/^@NODE\s+([A-Za-z0-9_-]+)\s+"([^"]*)"\s*$/i', $line, $match)) {
            $key = strtoupper($match[1]);
            if (isset($nodes[$key])) throw new RuntimeException('Duplicate manual topic');
            $nodes[$key] = ['title' => $match[2], 'body' => ''];
        } elseif (preg_match('/^@ENDNODE\b/i', $line)) {
            $key = null;
        } elseif ($key !== null) {
            $nodes[$key]['body'] .= $line . "\n";
        }
    }
    return $nodes;
}
function ar_guide_escape(string $value): string {
    return htmlspecialchars($value, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8');
}
function ar_guide_text(string $body): string {
    return preg_replace_callback('/@\{([^}]*)\}/', static function ($match) {
        return preg_match('/^"([^"]*)"\s+/s', $match[1], $label) ? $label[1] : '';
    }, $body);
}
function ar_guide_html(string $body, array $nodes): string {
    $html = ''; $stack = [];
    foreach (preg_split('/(@\{[^}]*\})/', $body, -1, PREG_SPLIT_DELIM_CAPTURE) as $part) {
        if (!str_starts_with($part, '@{') || !str_ends_with($part, '}')) {
            $html .= ar_guide_escape($part); continue;
        }
        $command = substr($part, 2, -1); $lower = strtolower(trim($command));
        $styles = ['b' => 'strong', 'i' => 'em', 'u' => 'u'];
        if (isset($styles[$lower])) {
            $tag = $styles[$lower]; $stack[] = $tag; $html .= '<'.$tag.'>';
        } elseif (in_array($lower, ['ub','ui','uu'], true)) {
            $tag = $styles[substr($lower, 1)];
            if (in_array($tag, $stack, true)) {
                do { $close = array_pop($stack); $html .= '</'.$close.'>'; } while ($close !== $tag);
            }
        } elseif (preg_match('/^"([^"]*)"\s+LINK\s+([A-Za-z0-9_-]+)(?:\s+\d+)?\s*$/i', $command, $link) && isset($nodes[strtoupper($link[2])])) {
            $html .= '<a href="manual.php?node='.rawurlencode(strtoupper($link[2])).'">'.ar_guide_escape($link[1]).'</a>';
        } else {
            // Unsupported Amiga commands are readable text, never HTML or actions.
            $html .= preg_match('/^"([^"]*)"\s+/s', $command, $label) ? ar_guide_escape($label[1]) : ar_guide_escape($part);
        }
    }
    while ($stack) $html .= '</'.array_pop($stack).'>';
    return $html;
}
