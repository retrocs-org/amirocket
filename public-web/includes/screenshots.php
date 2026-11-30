<?php
$groups = [
    'Conversations and writing' => [
        ['writing-message','Write a message','A multiline draft beneath a conversation with a selected code message','Draft a longer reply while keeping the conversation and formatting toolbar in view.'],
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
];
function usage_screenshot_figures($shots) {
    foreach ($shots as [$file,$caption,$alt,$description]) {
        $url=site_asset('assets/screenshots/'.$file.'.png'); ?>
<figure><a href="<?= site_escape($url) ?>" target="_blank" rel="noopener"><img src="<?= site_escape($url) ?>" alt="<?= site_escape($alt) ?>" loading="lazy"></a><figcaption><strong><?= site_escape($caption) ?></strong><span><?= site_escape($description) ?></span></figcaption></figure>
<?php }
} ?>
<section id="screenshots" class="native-gallery wrap" aria-labelledby="usage-title">
<div class="section-kicker">MORE FROM THE WORKBENCH</div>
<h2 id="usage-title">AmiRocket in use.</h2>
<p>Write messages, preview attachments and explore the client. Select an image to see it full size.</p>
<div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Conversations and writing']); ?></div>
<details class="screenshot-extra"><summary>Search and threads <span>3 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Find the right context']); ?></div></details>
<details class="screenshot-extra"><summary>Transfers, saved conversations and settings <span>5 screenshots</span></summary><div class="native-gallery-grid usage-gallery"><?php usage_screenshot_figures($groups['Manage your client']); ?></div></details>
<p class="screenshot-note">Interface examples may include development features; availability depends on your installed release.</p>
<p class="screenshot-note">Captured from the native AmiRocket interface in an AmigaOS 3.2.</p>
</section>
