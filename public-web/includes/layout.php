<?php
declare(strict_types=1);
function ar_site_header(bool $home = false): void { $prefix=$home?'':'index.php'; ?>
<header class="site-header wrap">
<a class="brand" href="index.php" aria-label="AmiRocket home"><img src="assets/amirocket.png" width="34" height="34" alt=""><span>AmiRocket</span></a>
<nav aria-label="Main navigation"><a href="<?= $prefix ?>#screenshots">Screenshots</a><a href="manual.php">Manual</a><a href="source.php">Source</a><a href="https://github.com/retrocs-org/amirocket">GitHub</a><a class="nav-download" href="<?= $prefix ?>#download">Download</a></nav>
</header>
<?php }
function ar_site_footer(): void { ?>
<footer class="site-footer wrap"><div class="footer-intro"><a class="brand" href="index.php"><img src="assets/amirocket.png" width="30" height="30" alt=""><span>AmiRocket</span></a><p>A new conversation.<br>A familiar place.</p></div><div class="footer-links"><nav aria-label="Client resources"><h2>The client</h2><a href="index.php#download">Download</a><a href="index.php#screenshots">Screenshots</a><a href="manual.php">Online manual</a><a href="help.php">Help &amp; troubleshooting</a></nav><nav aria-label="Project resources"><h2>The project</h2><a href="https://github.com/retrocs-org/amirocket">GitHub repository</a><a href="source.php">Build from source</a><a href="docs/sdk.md">Plugin SDK</a><a href="docs/LICENSE">GPL-3.0-or-later</a></nav><nav aria-label="Support resources"><h2>Good to know</h2><a href="compatibility.php">Compatibility</a><a href="known-issues.php">Known issues</a><a href="verify.php">Verify a download</a><a href="changelog.md">Website changelog</a></nav></div><div class="footer-bottom"><span>An independent Rocket.Chat client for AmigaOS.</span><?php site_build_footer(); ?></div></footer>
<?php }
