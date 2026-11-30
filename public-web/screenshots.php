<?php
require_once __DIR__.'/includes/page.php';
page_start('AmiRocket in use');
$groups = [
    'Conversations and writing' => [
        ['writing-message','Write a message','A multiline draft beneath a conversation with a selected code message','Draft a longer reply while keeping the conversation and formatting toolbar in view.'],
        ['chat-mocha','Follow the conversation','AmiRocket conversation with multiple workspaces and a formatted code block','Rooms, direct messages, code and reactions in the Catppuccin Mocha theme.'],
        ['chat-nord','Choose a different appearance','The native conversation interface in the Nord theme','The same conversation layout with another built-in theme.'],
        ['attachments','Preview and save attachments','Native image preview and file attachment cards with Open and Save actions','Expand a thumbnail, open an original externally or save a file from its attachment card.'],
    ],
    'Find the right context' => [
        ['search-results','Find a message','Conversation search showing two matching results and a text preview','Search within a conversation, select a result and read its preview.'],
        ['search-context','Read around a search result','Search context view marking the matching message among surrounding conversation','View surrounding messages, then return to the same results with Back to results.'],
        ['thread-actions','Reply in a thread','Message and thread window showing replies, a draft response and reaction controls','Read replies and prepare a response; quote, reaction and own-message editing controls stay together.'],
    ],
    'Manage your client' => [
        ['transfers','Watch a download','Transfer manager displaying example download progress and cancellation controls','Monitor transfers, cancel a job and inspect its destination or retry options.'],
        ['saved-conversations','Revisit saved conversations','Two saved text snapshots with cache size and expiry controls','Open a read-only snapshot, remove one entry or adjust automatic expiry.'],
        ['notifications','Set your notification preferences','Notification controls with automatic AmiNotis detection and message-preview privacy','Use a running AmiNotis service or the local fallback, and choose whether message text is included.'],
        ['preferences','Adjust the client','General preferences with preview, cache and performance settings','Tune previews, resources and appearance; Use applies settings for the session and Save keeps them.'],
        ['plugins','Manage extensions','Plugin preferences with activation and configuration controls','Inspect installed plugins and choose which extensions are active.'],
    ],
]; ?>
<p>Native interface examples, captured on AmigaOS 3.2. Click any image to open its full-size capture. Captions describe the pictured workflow; available controls can differ between installed releases.</p>
<nav class="help-topics" aria-label="Screenshot groups"><a href="#conversations">Conversations and writing</a><a href="#context">Finding context</a><a href="#controls">Client controls</a></nav>
<?php $ids=['conversations','context','controls'];$i=0;foreach($groups as $title=>$shots): ?>
<section id="<?= $ids[$i++] ?>"><h2><?= h($title) ?></h2><div class="native-gallery native-gallery-grid usage-gallery">
<?php foreach($shots as [$file,$caption,$alt,$description]):$url=site_asset('assets/screenshots/'.$file.'.png'); ?>
<figure><a href="<?= h($url) ?>" target="_blank" rel="noopener"><img src="<?= h($url) ?>" alt="<?= h($alt) ?>" loading="lazy"></a><figcaption><strong><?= h($caption) ?></strong><span><?= h($description) ?></span></figcaption></figure>
<?php endforeach; ?></div></section>
<?php endforeach; ?>
<p class="screenshot-note">Captured from the native AmiRocket interface in an AmigaOS 3.2.</p>
<p><a href="help.php">Usage and troubleshooting</a> · <a href="compatibility.php">What has been tested</a> · <a href="index.php#download">Downloads</a></p>
<?php page_end(); ?>
