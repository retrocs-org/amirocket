<?php require_once __DIR__.'/includes/page.php';page_start('Verify your download'); ?>
<p>A SHA-256 checksum lets you check that the archive you downloaded matches the published file. Verify the archive before extracting or transferring it to your Amiga.</p>
<ol><li>Download the archive and its matching <strong>SHA-256 checksum</strong> from the same <a href="index.php#download">published release</a>. Keep both in one directory.</li><li>Open a terminal in that directory. Replace the example filename below with the exact archive name you downloaded. Do not mix checksum files from different releases.</li><li>Check for <code>OK</code>, or compare all 64 hexadecimal characters. Uppercase and lowercase hex are equivalent.</li></ol>
<h2>macOS</h2><pre><code>shasum -a 256 -c AmiRocket-VERSION.lha.sha256</code></pre>
<h2>Linux</h2><pre><code>sha256sum -c AmiRocket-VERSION.lha.sha256</code></pre>
<p>A successful check prints <code>AmiRocket-VERSION.lha: OK</code>. If the checksum file names another archive, use that original filename or compute the hash directly and compare it:</p><pre><code>shasum -a 256 AmiRocket.lha</code></pre>
<h2>Windows PowerShell</h2><pre><code>Get-FileHash -Algorithm SHA256 -LiteralPath '.\AmiRocket-VERSION.lha'
Get-Content -LiteralPath '.\AmiRocket-VERSION.lha.sha256'</code></pre>
<p>Compare the Hash value with the first 64 characters in the checksum file. <a href="https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.utility/get-filehash">Microsoft’s Get-FileHash documentation</a> describes this command.</p>
<h2>On your Amiga</h2><p>If you have a SHA-256 utility, calculate the archive’s hash and compare all 64 characters with the published checksum. Command names and options depend on the utility; use its documentation. Otherwise verify on the computer used to download the archive, then transfer it without changing its contents.</p>
<h2>If it does not match</h2><p>Do not install that copy. Check that you used the correct release and that the download finished, then download both files again from the release page. A “file not found” error usually means the name or current directory is wrong, rather than a checksum mismatch.</p><p>A checksum establishes a match to the published bytes. It is not a digital signature or an independent guarantee that a download source is trustworthy.</p>
<?php page_end(); ?>
